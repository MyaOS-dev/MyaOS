#include "apic.h"
#include "atomic.h"
#include "gdt.h"
#include "heap.h"
#include "interrupts.h"
#include "paging.h"
#include <stddef.h>
#include <stdint.h>

#define IA32_APIC_BASE_MSR 0x1Bu
#define IA32_APIC_BASE_ENABLE (1ull << 11)
#define IA32_APIC_BASE_ADDR_MASK 0x000FFFFFFFFFF000ull
#define APIC_DEFAULT_PHYS_BASE 0xFEE00000u
#define IOAPIC_DEFAULT_PHYS_BASE 0xFEC00000u

#define APIC_REG_ID 0x020u
#define APIC_REG_EOI 0x0B0u
#define APIC_REG_SVR 0x0F0u
#define APIC_REG_ESR 0x280u
#define APIC_REG_ICR_LOW 0x300u
#define APIC_REG_ICR_HIGH 0x310u
#define APIC_REG_LVT_TIMER 0x320u
#define APIC_REG_LVT_LINT0 0x350u
#define APIC_REG_LVT_LINT1 0x360u
#define APIC_REG_LVT_ERROR 0x370u
#define APIC_REG_TIMER_INITCNT 0x380u
#define APIC_REG_TIMER_CURRCNT 0x390u
#define APIC_REG_TIMER_DIV 0x3E0u

#define APIC_SVR_ENABLE 0x00000100u
#define APIC_LVT_MASKED 0x00010000u
#define APIC_LVT_TIMER_PERIODIC 0x00020000u

#define APIC_ICR_DELIVERY_STATUS (1u << 12)
#define APIC_ICR_LEVEL_ASSERT (1u << 14)
#define APIC_ICR_TRIGGER_LEVEL (1u << 15)
#define APIC_ICR_DEST_SHORTHAND_ALL_OTHERS (3u << 18)
#define APIC_ICR_DELIVERY_FIXED (0u << 8)
#define APIC_ICR_DELIVERY_INIT (5u << 8)
#define APIC_ICR_DELIVERY_STARTUP (6u << 8)

#define IOAPIC_REG_ID 0x00u
#define IOAPIC_REG_VER 0x01u
#define IOAPIC_REDIR_BASE 0x10u

#define PIT_BASE_FREQUENCY 1193182u

#define APIC_MAX_CPUS 32u
#define AP_BOOT_STACK_SIZE (16u * 1024u)
#define AP_TRAMPOLINE_PHYS_BASE 0x8000u
#define AP_TRAMPOLINE_MAX_SIZE 4096u
#define AP_TRAMPOLINE_VECTOR ((uint32_t)(AP_TRAMPOLINE_PHYS_BASE >> 12))
#define AP_BOOT_WAIT_SPINS 100000u

#define ACPI_SIG_RSDP "RSD PTR "
#define ACPI_SIG_XSDT "XSDT"
#define ACPI_SIG_RSDT "RSDT"
#define ACPI_SIG_MADT "APIC"

#define ACPI_MADT_ENTRY_LOCAL_APIC 0u
#define ACPI_MADT_ENTRY_IO_APIC 1u
#define ACPI_MADT_LOCAL_APIC_ENABLED (1u << 0)
#define ACPI_MADT_LOCAL_APIC_ONLINE_CAPABLE (1u << 1)

typedef struct __attribute__((packed)) {
    char signature[8];
    uint8_t checksum;
    char oem_id[6];
    uint8_t revision;
    uint32_t rsdt_address;
    uint32_t length;
    uint64_t xsdt_address;
    uint8_t extended_checksum;
    uint8_t reserved[3];
} acpi_rsdp_t;

typedef struct __attribute__((packed)) {
    char signature[4];
    uint32_t length;
    uint8_t revision;
    uint8_t checksum;
    char oem_id[6];
    char oem_table_id[8];
    uint32_t oem_revision;
    uint32_t creator_id;
    uint32_t creator_revision;
} acpi_sdt_header_t;

typedef struct __attribute__((packed)) {
    acpi_sdt_header_t header;
    uint32_t lapic_address;
    uint32_t flags;
} acpi_madt_t;

typedef struct __attribute__((packed)) {
    uint8_t type;
    uint8_t length;
    uint8_t acpi_processor_id;
    uint8_t apic_id;
    uint32_t flags;
} acpi_madt_local_apic_t;

typedef struct __attribute__((packed)) {
    uint8_t type;
    uint8_t length;
    uint8_t ioapic_id;
    uint8_t reserved0;
    uint32_t ioapic_address;
    uint32_t gsi_base;
} acpi_madt_io_apic_t;

static volatile uint32_t* g_lapic_mmio;
static volatile uint32_t* g_ioapic_mmio;
static uint32_t g_ioapic_redir_count;
static uint32_t g_lapic_ticks_per_sec;
static uint8_t g_apic_enabled;
static uint8_t g_ioapic_present;
static uint8_t g_local_apic_id;
static const boot_info_t* g_boot_info;
static uint8_t g_cpu_apic_ids[APIC_MAX_CPUS];
static void* g_ap_stacks[APIC_MAX_CPUS];
static uint32_t g_cpu_total_count = 1u;
static volatile uint32_t g_cpu_online_count = 1u;
static volatile uint32_t g_ap_boot_done;
static volatile uint32_t g_ap_boot_apic_id;

extern uint8_t apic_smp_trampoline_start;
extern uint8_t apic_smp_trampoline_end;
extern uint8_t apic_smp_trampoline_cr3_ptr;
extern uint8_t apic_smp_trampoline_entry_ptr;
extern uint8_t apic_smp_trampoline_stack_ptr;

static void apic_smp_ap_entry(void);

static inline void io_out8(uint16_t port, uint8_t value) {
    __asm__ __volatile__("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t io_in8(uint16_t port) {
    uint8_t value;
    __asm__ __volatile__("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static inline void cpuid(uint32_t leaf, uint32_t subleaf, uint32_t* eax, uint32_t* ebx, uint32_t* ecx, uint32_t* edx) {
    uint32_t a;
    uint32_t b;
    uint32_t c;
    uint32_t d;

    __asm__ __volatile__("cpuid" : "=a"(a), "=b"(b), "=c"(c), "=d"(d) : "a"(leaf), "c"(subleaf));

    if (eax) {
        *eax = a;
    }
    if (ebx) {
        *ebx = b;
    }
    if (ecx) {
        *ecx = c;
    }
    if (edx) {
        *edx = d;
    }
}

static inline uint64_t rdmsr(uint32_t msr) {
    uint32_t lo;
    uint32_t hi;
    __asm__ __volatile__("rdmsr" : "=a"(lo), "=d"(hi) : "c"(msr));
    return ((uint64_t)hi << 32) | (uint64_t)lo;
}

static inline void wrmsr(uint32_t msr, uint64_t value) {
    uint32_t lo = (uint32_t)(value & 0xFFFFFFFFu);
    uint32_t hi = (uint32_t)(value >> 32);
    __asm__ __volatile__("wrmsr" : : "c"(msr), "a"(lo), "d"(hi));
}

static inline void cpu_relax(void) {
    __asm__ __volatile__("pause");
}

static void mem_copy(void* dst, const void* src, size_t size) {
    uint8_t* out = (uint8_t*)dst;
    const uint8_t* in = (const uint8_t*)src;

    if (!dst || !src || size == 0u) {
        return;
    }
    for (size_t i = 0; i < size; i++) {
        out[i] = in[i];
    }
}

static void mem_zero(void* dst, size_t size) {
    uint8_t* out = (uint8_t*)dst;

    if (!dst || size == 0u) {
        return;
    }
    for (size_t i = 0; i < size; i++) {
        out[i] = 0u;
    }
}

static uint8_t bytes_eq(const uint8_t* a, const char* b, uint32_t len) {
    if (!a || !b) {
        return 0u;
    }
    for (uint32_t i = 0; i < len; i++) {
        if (a[i] != (uint8_t)b[i]) {
            return 0u;
        }
    }
    return 1u;
}

static uint32_t read_u32_le(const uint8_t* data) {
    return (uint32_t)data[0] |
           ((uint32_t)data[1] << 8) |
           ((uint32_t)data[2] << 16) |
           ((uint32_t)data[3] << 24);
}

static uint64_t read_u64_le(const uint8_t* data) {
    return (uint64_t)data[0] |
           ((uint64_t)data[1] << 8) |
           ((uint64_t)data[2] << 16) |
           ((uint64_t)data[3] << 24) |
           ((uint64_t)data[4] << 32) |
           ((uint64_t)data[5] << 40) |
           ((uint64_t)data[6] << 48) |
           ((uint64_t)data[7] << 56);
}

static uint8_t acpi_checksum_ok(const void* table, uint32_t length) {
    const uint8_t* bytes = (const uint8_t*)table;
    uint8_t sum = 0u;

    if (!bytes || length == 0u) {
        return 0u;
    }

    for (uint32_t i = 0u; i < length; i++) {
        sum = (uint8_t)(sum + bytes[i]);
    }
    return sum == 0u ? 1u : 0u;
}

static const acpi_rsdp_t* apic_get_rsdp(void) {
    const acpi_rsdp_t* rsdp;

    if (!g_boot_info || g_boot_info->acpi_rsdp == 0u) {
        return NULL;
    }

    rsdp = (const acpi_rsdp_t*)paging_phys_to_ptr(g_boot_info->acpi_rsdp);
    if (!bytes_eq((const uint8_t*)rsdp->signature, ACPI_SIG_RSDP, 8u)) {
        return NULL;
    }
    if (!acpi_checksum_ok(rsdp, 20u)) {
        return NULL;
    }
    if (rsdp->revision >= 2u) {
        if (rsdp->length < sizeof(acpi_rsdp_t)) {
            return NULL;
        }
        if (!acpi_checksum_ok(rsdp, rsdp->length)) {
            return NULL;
        }
    }

    return rsdp;
}

static uint8_t acpi_sdt_valid(const acpi_sdt_header_t* header, const char* signature) {
    if (!header || header->length < sizeof(acpi_sdt_header_t)) {
        return 0u;
    }
    if (signature && !bytes_eq((const uint8_t*)header->signature, signature, 4u)) {
        return 0u;
    }
    if (!acpi_checksum_ok(header, header->length)) {
        return 0u;
    }
    return 1u;
}

static const acpi_sdt_header_t* apic_find_table(const char* signature) {
    const acpi_rsdp_t* rsdp = apic_get_rsdp();

    if (!rsdp || !signature) {
        return NULL;
    }

    if ((g_boot_info->acpi_revision >= 2u || rsdp->revision >= 2u) && rsdp->xsdt_address != 0u) {
        const acpi_sdt_header_t* xsdt = (const acpi_sdt_header_t*)paging_phys_to_ptr(rsdp->xsdt_address);
        if (acpi_sdt_valid(xsdt, ACPI_SIG_XSDT)) {
            const uint8_t* entries = (const uint8_t*)xsdt + sizeof(acpi_sdt_header_t);
            uint32_t entry_bytes = xsdt->length - (uint32_t)sizeof(acpi_sdt_header_t);
            uint32_t count = entry_bytes / 8u;

            for (uint32_t i = 0; i < count; i++) {
                uint64_t addr = read_u64_le(entries + i * 8u);
                const acpi_sdt_header_t* table = (const acpi_sdt_header_t*)paging_phys_to_ptr(addr);
                if (acpi_sdt_valid(table, signature)) {
                    return table;
                }
            }
        }
    }

    if (rsdp->rsdt_address != 0u) {
        const acpi_sdt_header_t* rsdt = (const acpi_sdt_header_t*)paging_phys_to_ptr((uint64_t)rsdp->rsdt_address);
        if (acpi_sdt_valid(rsdt, ACPI_SIG_RSDT)) {
            const uint8_t* entries = (const uint8_t*)rsdt + sizeof(acpi_sdt_header_t);
            uint32_t entry_bytes = rsdt->length - (uint32_t)sizeof(acpi_sdt_header_t);
            uint32_t count = entry_bytes / 4u;

            for (uint32_t i = 0; i < count; i++) {
                uint64_t addr = (uint64_t)read_u32_le(entries + i * 4u);
                const acpi_sdt_header_t* table = (const acpi_sdt_header_t*)paging_phys_to_ptr(addr);
                if (acpi_sdt_valid(table, signature)) {
                    return table;
                }
            }
        }
    }

    return NULL;
}

static inline uint32_t lapic_read(uint32_t reg) {
    volatile uint32_t* ptr;

    if (!g_lapic_mmio) {
        return 0u;
    }

    ptr = (volatile uint32_t*)(uintptr_t)((uintptr_t)g_lapic_mmio + reg);
    return *ptr;
}

static inline void lapic_write(uint32_t reg, uint32_t value) {
    volatile uint32_t* ptr;

    if (!g_lapic_mmio) {
        return;
    }

    ptr = (volatile uint32_t*)(uintptr_t)((uintptr_t)g_lapic_mmio + reg);
    *ptr = value;
    (void)lapic_read(APIC_REG_ID);
}

static inline uint32_t ioapic_read(uint32_t reg) {
    volatile uint32_t* sel;
    volatile uint32_t* data;

    if (!g_ioapic_mmio) {
        return 0xFFFFFFFFu;
    }

    sel = (volatile uint32_t*)(uintptr_t)((uintptr_t)g_ioapic_mmio + 0x00u);
    data = (volatile uint32_t*)(uintptr_t)((uintptr_t)g_ioapic_mmio + 0x10u);
    *sel = reg;
    return *data;
}

static inline void ioapic_write(uint32_t reg, uint32_t value) {
    volatile uint32_t* sel;
    volatile uint32_t* data;

    if (!g_ioapic_mmio) {
        return;
    }

    sel = (volatile uint32_t*)(uintptr_t)((uintptr_t)g_ioapic_mmio + 0x00u);
    data = (volatile uint32_t*)(uintptr_t)((uintptr_t)g_ioapic_mmio + 0x10u);
    *sel = reg;
    *data = value;
}

static int apic_cpu_supported(void) {
    uint32_t edx = 0;

    cpuid(1u, 0u, NULL, NULL, NULL, &edx);
    return (edx & (1u << 9)) ? 1 : 0;
}

static uint32_t ioapic_sanitize_redir_count(uint32_t count) {
    if (count == 0u || count > 120u) {
        return 0u;
    }
    return count;
}

static int lapic_calibrate_with_pit(uint32_t* out_ticks_per_sec) {
    uint16_t pit_reload;
    uint32_t elapsed;
    uint32_t timeout;
    uint8_t port61_before;

    if (!out_ticks_per_sec) {
        return -1;
    }

    port61_before = io_in8(0x61u);

    io_out8(0x61u, (uint8_t)((port61_before & (uint8_t)~0x02u) | 0x01u));
    io_out8(0x43u, 0xB0u);

    pit_reload = (uint16_t)(PIT_BASE_FREQUENCY / 100u);
    if (pit_reload == 0u) {
        pit_reload = 1u;
    }
    io_out8(0x42u, (uint8_t)(pit_reload & 0xFFu));
    io_out8(0x42u, (uint8_t)((pit_reload >> 8) & 0xFFu));

    timeout = 0u;
    while ((io_in8(0x61u) & 0x20u) != 0u) {
        timeout++;
        if (timeout > 1000000u) {
            io_out8(0x61u, port61_before);
            return -1;
        }
    }

    lapic_write(APIC_REG_TIMER_DIV, 0x03u);
    lapic_write(APIC_REG_LVT_TIMER, APIC_LVT_MASKED);
    lapic_write(APIC_REG_TIMER_INITCNT, 0xFFFFFFFFu);

    timeout = 0u;
    while ((io_in8(0x61u) & 0x20u) == 0u) {
        timeout++;
        if (timeout > 10000000u) {
            io_out8(0x61u, port61_before);
            return -1;
        }
    }

    elapsed = 0xFFFFFFFFu - lapic_read(APIC_REG_TIMER_CURRCNT);
    io_out8(0x61u, port61_before);

    if (elapsed == 0u) {
        return -1;
    }

    {
        uint64_t ticks = (uint64_t)elapsed * 100ull;
        if (ticks > 0xFFFFFFFFull) {
            ticks = 0xFFFFFFFFull;
        }
        *out_ticks_per_sec = (uint32_t)ticks;
    }

    if (*out_ticks_per_sec < 1000u) {
        return -1;
    }

    return 0;
}

static void apic_add_cpu(uint8_t apic_id) {
    for (uint32_t i = 0u; i < g_cpu_total_count; i++) {
        if (g_cpu_apic_ids[i] == apic_id) {
            return;
        }
    }
    if (g_cpu_total_count >= APIC_MAX_CPUS) {
        return;
    }

    g_cpu_apic_ids[g_cpu_total_count++] = apic_id;
}

static void apic_parse_topology(uint32_t* out_ioapic_phys) {
    const acpi_sdt_header_t* header;
    const acpi_madt_t* madt;
    uint32_t ioapic_phys = IOAPIC_DEFAULT_PHYS_BASE;

    g_cpu_total_count = 0u;
    mem_zero(g_cpu_apic_ids, sizeof(g_cpu_apic_ids));

    header = apic_find_table(ACPI_SIG_MADT);
    if (header && header->length >= sizeof(acpi_madt_t)) {
        madt = (const acpi_madt_t*)header;

        if (madt->header.length > sizeof(acpi_madt_t)) {
            const uint8_t* entries = (const uint8_t*)madt + sizeof(acpi_madt_t);
            uint32_t total = madt->header.length - (uint32_t)sizeof(acpi_madt_t);
            uint32_t off = 0u;

            while (off + 2u <= total) {
                uint8_t type = entries[off + 0u];
                uint8_t len = entries[off + 1u];

                if (len < 2u || off + len > total) {
                    break;
                }

                if (type == ACPI_MADT_ENTRY_LOCAL_APIC && len >= sizeof(acpi_madt_local_apic_t)) {
                    const acpi_madt_local_apic_t* cpu = (const acpi_madt_local_apic_t*)(const void*)(entries + off);
                    uint32_t flags = cpu->flags;
                    if ((flags & (ACPI_MADT_LOCAL_APIC_ENABLED | ACPI_MADT_LOCAL_APIC_ONLINE_CAPABLE)) != 0u) {
                        apic_add_cpu(cpu->apic_id);
                    }
                } else if (type == ACPI_MADT_ENTRY_IO_APIC && len >= sizeof(acpi_madt_io_apic_t)) {
                    const acpi_madt_io_apic_t* io = (const acpi_madt_io_apic_t*)(const void*)(entries + off);
                    if (io->ioapic_address != 0u) {
                        ioapic_phys = io->ioapic_address;
                    }
                }

                off += len;
            }
        }
    }

    apic_add_cpu(g_local_apic_id);
    if (g_cpu_total_count == 0u) {
        g_cpu_apic_ids[0] = g_local_apic_id;
        g_cpu_total_count = 1u;
    }

    if (out_ioapic_phys) {
        *out_ioapic_phys = ioapic_phys;
    }
}

static uint8_t apic_local_id_runtime(void) {
    if (!g_apic_enabled) {
        return g_local_apic_id;
    }
    return (uint8_t)((lapic_read(APIC_REG_ID) >> 24) & 0xFFu);
}

static void apic_program_local_apic_defaults(uint8_t keep_timer_masked) {
    uint32_t svr;

    svr = lapic_read(APIC_REG_SVR);
    lapic_write(APIC_REG_SVR, (svr & 0xFFFFFF00u) | APIC_SVR_ENABLE | 0xFFu);

    if (keep_timer_masked) {
        lapic_write(APIC_REG_LVT_TIMER, APIC_LVT_MASKED);
    }
    lapic_write(APIC_REG_LVT_LINT0, APIC_LVT_MASKED);
    lapic_write(APIC_REG_LVT_LINT1, APIC_LVT_MASKED);
    lapic_write(APIC_REG_LVT_ERROR, APIC_LVT_MASKED | 0xFEu);
    lapic_write(APIC_REG_ESR, 0u);
    lapic_write(APIC_REG_ESR, 0u);
    lapic_write(APIC_REG_EOI, 0u);
}

static int lapic_wait_icr_idle(uint32_t spin_limit) {
    for (uint32_t i = 0u; i < spin_limit; i++) {
        if ((lapic_read(APIC_REG_ICR_LOW) & APIC_ICR_DELIVERY_STATUS) == 0u) {
            return 0;
        }
        cpu_relax();
    }
    return -1;
}

static int lapic_send_ipi(uint8_t apic_id, uint32_t icr_low) {
    if (lapic_wait_icr_idle(1000000u) != 0) {
        return -1;
    }

    lapic_write(APIC_REG_ICR_HIGH, ((uint32_t)apic_id) << 24);
    lapic_write(APIC_REG_ICR_LOW, icr_low);

    if (lapic_wait_icr_idle(1000000u) != 0) {
        return -1;
    }

    return 0;
}

static void apic_busy_wait(uint32_t spins) {
    for (uint32_t i = 0u; i < spins; i++) {
        cpu_relax();
    }
}

static size_t apic_trampoline_offset(const uint8_t* symbol_addr) {
    return (size_t)((uintptr_t)symbol_addr - (uintptr_t)&apic_smp_trampoline_start);
}

static int apic_prepare_trampoline(uint64_t stack_top) {
    uint8_t* dst = (uint8_t*)paging_phys_to_ptr(AP_TRAMPOLINE_PHYS_BASE);
    const uint8_t* src = (const uint8_t*)(uintptr_t)&apic_smp_trampoline_start;
    size_t size = (size_t)((uintptr_t)&apic_smp_trampoline_end - (uintptr_t)&apic_smp_trampoline_start);
    size_t off_cr3 = apic_trampoline_offset((const uint8_t*)(uintptr_t)&apic_smp_trampoline_cr3_ptr);
    size_t off_entry = apic_trampoline_offset((const uint8_t*)(uintptr_t)&apic_smp_trampoline_entry_ptr);
    size_t off_stack = apic_trampoline_offset((const uint8_t*)(uintptr_t)&apic_smp_trampoline_stack_ptr);

    if (size == 0u || size > AP_TRAMPOLINE_MAX_SIZE) {
        return -1;
    }
    if (off_cr3 + sizeof(uint64_t) > size || off_entry + sizeof(uint64_t) > size || off_stack + sizeof(uint64_t) > size) {
        return -1;
    }
    if (!dst) {
        return -1;
    }

    mem_copy(dst, src, size);
    *(volatile uint64_t*)(void*)(dst + off_cr3) = paging_kernel_cr3();
    *(volatile uint64_t*)(void*)(dst + off_entry) = (uint64_t)(uintptr_t)&apic_smp_ap_entry;
    *(volatile uint64_t*)(void*)(dst + off_stack) = stack_top;

    __asm__ __volatile__("" : : : "memory");
    return 0;
}

static int apic_start_one_ap(uint8_t apic_id, uint32_t cpu_slot) {
    void* stack_raw;
    uint64_t stack_top;

    if (cpu_slot >= APIC_MAX_CPUS) {
        return -1;
    }

    stack_raw = kmalloc(AP_BOOT_STACK_SIZE + 16u);
    if (!stack_raw) {
        return -1;
    }
    g_ap_stacks[cpu_slot] = stack_raw;

    stack_top = ((uint64_t)(uintptr_t)stack_raw + (uint64_t)AP_BOOT_STACK_SIZE + 15ull) & ~0xFull;

    if (apic_prepare_trampoline(stack_top) != 0) {
        return -1;
    }

    mya_atomic_store_u32(&g_ap_boot_apic_id, 0xFFFFFFFFu);
    mya_atomic_store_u32(&g_ap_boot_done, 0u);

    (void)lapic_send_ipi(apic_id, APIC_ICR_DELIVERY_INIT | APIC_ICR_LEVEL_ASSERT | APIC_ICR_TRIGGER_LEVEL);
    apic_busy_wait(200000u);

    (void)lapic_send_ipi(apic_id, APIC_ICR_DELIVERY_STARTUP | AP_TRAMPOLINE_VECTOR);
    apic_busy_wait(100000u);
    (void)lapic_send_ipi(apic_id, APIC_ICR_DELIVERY_STARTUP | AP_TRAMPOLINE_VECTOR);

    for (uint32_t spin = 0u; spin < AP_BOOT_WAIT_SPINS; spin++) {
        uint32_t done = mya_atomic_load_u32(&g_ap_boot_done);
        if (done != 0u) {
            uint32_t boot_id = mya_atomic_load_u32(&g_ap_boot_apic_id);
            if (boot_id == (uint32_t)apic_id) {
                return 0;
            }
        }
        apic_busy_wait(256u);
    }

    return -1;
}

static void apic_start_other_cpus(void) {
    if (!g_apic_enabled || g_cpu_total_count <= 1u) {
        return;
    }

    for (uint32_t i = 0u; i < g_cpu_total_count; i++) {
        uint8_t apic_id = g_cpu_apic_ids[i];

        if (apic_id == g_local_apic_id) {
            continue;
        }
        (void)apic_start_one_ap(apic_id, i);
    }
}

static void apic_smp_ap_entry(void) {
    uint32_t local_id = 0u;

    gdt_init_ap();
    interrupts_init_ap();
    apic_program_local_apic_defaults(1u);
    local_id = apic_local_id_runtime();

    mya_atomic_store_u32(&g_ap_boot_apic_id, local_id);
    mya_atomic_store_u32(&g_ap_boot_done, 1u);
    (void)mya_atomic_fetch_add_u32(&g_cpu_online_count, 1u);

    interrupts_enable();
    for (;;) {
        __asm__ __volatile__("hlt");
    }
}

void apic_set_boot_info(const boot_info_t* boot) {
    g_boot_info = boot;
}

int apic_init(void) {
    uint64_t apic_base;
    uint64_t lapic_phys;
    uint32_t ver;
    uint32_t io_ver;
    uint32_t redir_count;
    uint32_t ioapic_phys = IOAPIC_DEFAULT_PHYS_BASE;

    g_lapic_mmio = NULL;
    g_ioapic_mmio = NULL;
    g_ioapic_redir_count = 0u;
    g_lapic_ticks_per_sec = 0u;
    g_apic_enabled = 0u;
    g_ioapic_present = 0u;
    g_local_apic_id = 0u;
    g_cpu_total_count = 1u;
    g_cpu_online_count = 1u;
    g_ap_boot_done = 0u;
    g_ap_boot_apic_id = 0xFFFFFFFFu;
    mem_zero(g_cpu_apic_ids, sizeof(g_cpu_apic_ids));
    mem_zero(g_ap_stacks, sizeof(g_ap_stacks));

    if (!apic_cpu_supported()) {
        return -1;
    }

    apic_base = rdmsr(IA32_APIC_BASE_MSR);
    apic_base |= IA32_APIC_BASE_ENABLE;
    wrmsr(IA32_APIC_BASE_MSR, apic_base);

    lapic_phys = apic_base & IA32_APIC_BASE_ADDR_MASK;
    if (lapic_phys == 0u) {
        lapic_phys = APIC_DEFAULT_PHYS_BASE;
    }

    g_lapic_mmio = (volatile uint32_t*)paging_phys_to_ptr(lapic_phys);
    ver = lapic_read(APIC_REG_SVR);
    if (ver == 0xFFFFFFFFu) {
        g_lapic_mmio = NULL;
        return -1;
    }

    g_local_apic_id = (uint8_t)((lapic_read(APIC_REG_ID) >> 24) & 0xFFu);
    apic_program_local_apic_defaults(1u);
    g_apic_enabled = 1u;

    apic_parse_topology(&ioapic_phys);
    g_ioapic_mmio = (volatile uint32_t*)paging_phys_to_ptr(ioapic_phys);

    io_ver = ioapic_read(IOAPIC_REG_VER);
    if (io_ver != 0xFFFFFFFFu) {
        redir_count = ((io_ver >> 16) & 0xFFu) + 1u;
        redir_count = ioapic_sanitize_redir_count(redir_count);
        if (redir_count > 0u) {
            g_ioapic_redir_count = redir_count;
            g_ioapic_present = 1u;

            for (uint32_t i = 0; i < g_ioapic_redir_count; i++) {
                uint32_t low_reg = IOAPIC_REDIR_BASE + i * 2u;
                uint32_t high_reg = low_reg + 1u;

                ioapic_write(high_reg, ((uint32_t)g_local_apic_id) << 24);
                ioapic_write(low_reg, APIC_LVT_MASKED | 0x20u);
            }
        }
    }

    (void)ioapic_read(IOAPIC_REG_ID);
    apic_start_other_cpus();
    return 0;
}

int apic_is_enabled(void) {
    return g_apic_enabled ? 1 : 0;
}

uint8_t apic_local_id(void) {
    return g_local_apic_id;
}

uint32_t apic_current_cpu_index(void) {
    uint8_t local_id = apic_local_id_runtime();

    for (uint32_t i = 0u; i < g_cpu_total_count; i++) {
        if (g_cpu_apic_ids[i] == local_id) {
            return i;
        }
    }
    return 0u;
}

uint32_t apic_cpu_count(void) {
    return g_cpu_total_count;
}

uint32_t apic_online_cpu_count(void) {
    return mya_atomic_load_u32(&g_cpu_online_count);
}

void apic_send_eoi(void) {
    if (!g_apic_enabled) {
        return;
    }
    lapic_write(APIC_REG_EOI, 0u);
}

int apic_send_ipi_all_others(uint8_t vector) {
    uint32_t icr_low;

    if (!g_apic_enabled) {
        return -1;
    }
    if (vector < 16u) {
        return -1;
    }

    if (lapic_wait_icr_idle(1000000u) != 0) {
        return -1;
    }

    icr_low = APIC_ICR_DELIVERY_FIXED |
              APIC_ICR_DEST_SHORTHAND_ALL_OTHERS |
              (uint32_t)vector;
    lapic_write(APIC_REG_ICR_LOW, icr_low);

    if (lapic_wait_icr_idle(1000000u) != 0) {
        return -1;
    }

    return 0;
}

int apic_timer_start(uint32_t hz, uint8_t vector, uint32_t* out_actual_hz) {
    uint32_t init_count;
    uint32_t actual_hz;

    if (!g_apic_enabled) {
        return -1;
    }

    if (hz == 0u) {
        hz = 100u;
    } else if (hz > 2000u) {
        hz = 2000u;
    }

    if (g_lapic_ticks_per_sec == 0u) {
        if (lapic_calibrate_with_pit(&g_lapic_ticks_per_sec) != 0) {
            g_lapic_ticks_per_sec = 100000000u;
        }
    }

    init_count = g_lapic_ticks_per_sec / hz;
    if (init_count == 0u) {
        init_count = 1u;
    }
    actual_hz = g_lapic_ticks_per_sec / init_count;
    if (actual_hz == 0u) {
        actual_hz = hz;
    }

    lapic_write(APIC_REG_TIMER_DIV, 0x03u);
    lapic_write(APIC_REG_LVT_TIMER, APIC_LVT_TIMER_PERIODIC | (uint32_t)vector);
    lapic_write(APIC_REG_TIMER_INITCNT, init_count);

    if (out_actual_hz) {
        *out_actual_hz = actual_hz;
    }
    return 0;
}

int ioapic_is_present(void) {
    return g_ioapic_present ? 1 : 0;
}

int ioapic_route_irq(uint8_t irq, uint8_t vector, uint8_t masked) {
    uint32_t low_reg;
    uint32_t high_reg;
    uint32_t low;
    uint32_t high;

    if (!g_apic_enabled || !g_ioapic_present) {
        return -1;
    }
    if ((uint32_t)irq >= g_ioapic_redir_count) {
        return -1;
    }

    low_reg = IOAPIC_REDIR_BASE + (uint32_t)irq * 2u;
    high_reg = low_reg + 1u;
    low = (uint32_t)vector;
    if (masked) {
        low |= APIC_LVT_MASKED;
    }
    high = ((uint32_t)g_local_apic_id) << 24;

    ioapic_write(high_reg, high);
    ioapic_write(low_reg, low);
    return 0;
}
