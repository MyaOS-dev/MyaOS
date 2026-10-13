#include "gdt.h"
#include "apic.h"
#include <stddef.h>
#include <stdint.h>

#define GDT_ENTRIES 10u
#define GDT_MAX_CPUS 32u

typedef struct __attribute__((packed)) {
    uint16_t limit;
    uint64_t base;
} gdtr_t;

typedef struct __attribute__((packed)) {
    uint32_t reserved0;
    uint64_t rsp0;
    uint64_t rsp1;
    uint64_t rsp2;
    uint64_t reserved1;
    uint64_t ist1;
    uint64_t ist2;
    uint64_t ist3;
    uint64_t ist4;
    uint64_t ist5;
    uint64_t ist6;
    uint64_t ist7;
    uint64_t reserved2;
    uint16_t reserved3;
    uint16_t iopb_offset;
} tss_t;

static uint64_t g_gdt[GDT_MAX_CPUS][GDT_ENTRIES];
static tss_t g_tss[GDT_MAX_CPUS];

static uint32_t gdt_cpu_index(void) {
    uint32_t idx = 0u;

    if (apic_is_enabled()) {
        idx = apic_current_cpu_index();
    }
    if (idx >= GDT_MAX_CPUS) {
        idx = 0u;
    }
    return idx;
}

static void mem_zero(void* ptr, size_t size) {
    uint8_t* p = (uint8_t*)ptr;
    for (size_t i = 0; i < size; i++) {
        p[i] = 0;
    }
}

static uint64_t make_seg_descriptor(uint8_t access, uint8_t flags) {
    uint64_t desc = 0;

    desc |= 0xFFFFULL;
    desc |= ((uint64_t)access) << 40;
    desc |= 0xFULL << 48;
    desc |= ((uint64_t)(flags & 0x0Fu)) << 52;
    return desc;
}

static void set_tss_descriptor(uint64_t* gdt_table, uint16_t selector, const tss_t* tss, uint32_t limit) {
    uint64_t base = (uint64_t)(uintptr_t)tss;
    uint32_t index = (uint32_t)(selector >> 3);
    uint64_t low = 0;
    uint64_t high = 0;

    low |= (uint64_t)(limit & 0xFFFFu);
    low |= (base & 0xFFFFFFULL) << 16;
    low |= (uint64_t)0x89u << 40;
    low |= (uint64_t)((limit >> 16) & 0xFu) << 48;
    low |= (base & 0xFF000000ULL) << 32;

    high = base >> 32;

    gdt_table[index] = low;
    gdt_table[index + 1u] = high;
}

static void load_gdt_and_segments(uint64_t* gdt_table) {
    gdtr_t gdtr;
    uint16_t data_sel = (uint16_t)GDT_SEL_KERNEL_DATA;

    gdtr.limit = (uint16_t)(GDT_ENTRIES * sizeof(uint64_t) - 1u);
    gdtr.base = (uint64_t)(uintptr_t)gdt_table;

    __asm__ __volatile__("lgdt %0" : : "m"(gdtr) : "memory");

    __asm__ __volatile__(
        "pushq %[cs]\n"
        "leaq 1f(%%rip), %%rax\n"
        "pushq %%rax\n"
        "lretq\n"
        "1:\n"
        "mov %[ds], %%ds\n"
        "mov %[ds], %%es\n"
        "mov %[ds], %%ss\n"
        "mov %[ds], %%fs\n"
        "mov %[ds], %%gs\n"
        :
        : [cs] "i"((uint64_t)GDT_SEL_KERNEL_CODE), [ds] "r"(data_sel)
        : "rax", "memory"
    );
}

static void gdt_init_for_cpu(uint32_t cpu_index) {
    uint64_t* gdt_table;
    tss_t* tss;
    uint16_t tss_sel = (uint16_t)GDT_SEL_TSS;

    if (cpu_index >= GDT_MAX_CPUS) {
        cpu_index = 0u;
    }

    gdt_table = g_gdt[cpu_index];
    tss = &g_tss[cpu_index];

    mem_zero(gdt_table, GDT_ENTRIES * sizeof(uint64_t));
    mem_zero(tss, sizeof(*tss));

    gdt_table[0] = 0;
    gdt_table[1] = make_seg_descriptor(0x9Au, 0xAu);
    gdt_table[2] = make_seg_descriptor(0x92u, 0xCu);
    gdt_table[3] = make_seg_descriptor(0xF2u, 0xCu);
    gdt_table[4] = make_seg_descriptor(0xFAu, 0xAu);
    /* Keep firmware-compatible selectors valid. */
    gdt_table[5] = make_seg_descriptor(0x92u, 0xCu);
    gdt_table[6] = make_seg_descriptor(0x92u, 0xCu);
    gdt_table[7] = make_seg_descriptor(0x9Au, 0xAu);

    tss->iopb_offset = (uint16_t)sizeof(*tss);
    set_tss_descriptor(gdt_table, tss_sel, tss, (uint32_t)(sizeof(*tss) - 1u));

    load_gdt_and_segments(gdt_table);
    __asm__ __volatile__("ltr %0" : : "r"(tss_sel) : "memory");
}

void gdt_set_kernel_stack(uint64_t rsp0) {
    uint32_t cpu_index = gdt_cpu_index();
    g_tss[cpu_index].rsp0 = rsp0;
}

uint16_t gdt_kernel_code_selector(void) {
    return (uint16_t)GDT_SEL_KERNEL_CODE;
}

uint16_t gdt_kernel_data_selector(void) {
    return (uint16_t)GDT_SEL_KERNEL_DATA;
}

uint16_t gdt_user_code_selector(void) {
    return (uint16_t)(GDT_SEL_USER_CODE | 0x3u);
}

uint16_t gdt_user_data_selector(void) {
    return (uint16_t)(GDT_SEL_USER_DATA | 0x3u);
}

void gdt_init(void) {
    gdt_init_for_cpu(0u);
}

void gdt_init_ap(void) {
    gdt_init_for_cpu(gdt_cpu_index());
}
