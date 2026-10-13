#include "interrupts.h"
#include "apic.h"
#include "atomic.h"
#include "blockio.h"
#include "e1000.h"
#include "keyboard.h"
#include "panic.h"
#include "scheduler.h"
#include "syscall.h"
#include "timer.h"
#include <stddef.h>
#include <stdint.h>

#define IRQ_VECTOR_TIMER 32u
#define IRQ_VECTOR_KEYBOARD 33u
#define IRQ_VECTOR_E1000_MSI 0x50u
#define IRQ_VECTOR_SMP_RESCHED 0xF1u
#define INTERRUPT_MAX_CPUS 32u
#define KERNEL_LOCK_OWNER_NONE 0xFFFFFFFFu

typedef struct __attribute__((packed)) {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t ist;
    uint8_t type_attr;
    uint16_t offset_mid;
    uint32_t offset_high;
    uint32_t zero;
} idt_entry_t;

typedef struct __attribute__((packed)) {
    uint16_t limit;
    uint64_t base;
} idtr_t;

extern void* isr_stub_table[256];

static idt_entry_t g_idt[256];
static volatile uint32_t g_kernel_lock;
static volatile uint32_t g_kernel_lock_owner = KERNEL_LOCK_OWNER_NONE;
static volatile uint32_t g_kernel_lock_depth;
static volatile uint32_t g_interrupt_depth[INTERRUPT_MAX_CPUS];

typedef struct {
    uint64_t rax;
    uint64_t rbx;
    uint64_t rcx;
    uint64_t rdx;
    uint64_t rsi;
    uint64_t rdi;
    uint64_t rbp;
    uint64_t r8;
    uint64_t r9;
    uint64_t r10;
    uint64_t r11;
    uint64_t r12;
    uint64_t r13;
    uint64_t r14;
    uint64_t r15;
    uint64_t vector;
    uint64_t error_code;
    uint64_t rip;
    uint64_t cs;
    uint64_t rflags;
    uint64_t rsp;
    uint64_t ss;
} interrupt_context_t;

static inline void out8(uint16_t port, uint8_t value) {
    __asm__ __volatile__("outb %0, %1" : : "a"(value), "Nd"(port));
}

#if MYAOS_DEBUG
static void debug_puts(const char* text) {
    if (!text) {
        return;
    }
    while (*text) {
        out8(0xE9u, (uint8_t)*text++);
    }
}

static void debug_put_hex64(uint64_t value) {
    static const char hex[] = "0123456789ABCDEF";
    debug_puts("0x");
    for (uint32_t shift = 60u; shift > 0u; shift -= 4u) {
        out8(0xE9u, (uint8_t)hex[(value >> shift) & 0xFu]);
    }
    out8(0xE9u, (uint8_t)hex[value & 0xFu]);
}

static void debug_user_page_fault(const interrupt_context_t* frame, uint64_t fault_addr, uint64_t error_code) {
    char proc_name[SCHED_PROC_NAME_MAX];

    debug_puts("[pf] rip=");
    debug_put_hex64(frame ? frame->rip : 0u);
    debug_puts(" cr2=");
    debug_put_hex64(fault_addr);
    debug_puts(" err=");
    debug_put_hex64(error_code);
    debug_puts(" rsp=");
    debug_put_hex64(frame ? frame->rsp : 0u);
    debug_puts(" rbp=");
    debug_put_hex64(frame ? frame->rbp : 0u);
    debug_puts(" rax=");
    debug_put_hex64(frame ? frame->rax : 0u);
    debug_puts(" rdi=");
    debug_put_hex64(frame ? frame->rdi : 0u);
    debug_puts(" rsi=");
    debug_put_hex64(frame ? frame->rsi : 0u);
    debug_puts(" pid=");
    debug_put_hex64((uint64_t)(uint32_t)scheduler_current_pid());
    proc_name[0] = '\0';
    if (scheduler_proc_name_get_current(proc_name, sizeof(proc_name)) == 0 && proc_name[0]) {
        debug_puts(" proc=");
        debug_puts(proc_name);
    }
    debug_puts("\n");
}

static void debug_exception_frame(const interrupt_context_t* frame, uint64_t vector, uint64_t error_code) {
    debug_puts("[ex] vector=");
    debug_put_hex64(vector);
    debug_puts(" err=");
    debug_put_hex64(error_code);
    debug_puts(" rip=");
    debug_put_hex64(frame ? frame->rip : 0u);
    debug_puts(" cs=");
    debug_put_hex64(frame ? frame->cs : 0u);
    debug_puts(" rflags=");
    debug_put_hex64(frame ? frame->rflags : 0u);
    debug_puts(" rsp=");
    debug_put_hex64(frame ? frame->rsp : 0u);
    debug_puts(" ss=");
    debug_put_hex64(frame ? frame->ss : 0u);
    debug_puts("\n");
}
#else
static void debug_exception_frame(const interrupt_context_t* frame, uint64_t vector, uint64_t error_code) {
    (void)frame;
    (void)vector;
    (void)error_code;
}
#endif

static inline void cpu_relax(void) {
    __asm__ __volatile__("pause");
}

static uint32_t kernel_lock_cpu_index(void) {
    uint32_t cpu = 0u;
    if (apic_is_enabled()) {
        cpu = apic_current_cpu_index();
    }
    return cpu;
}

static void kernel_lock_acquire(void) {
    uint32_t cpu = kernel_lock_cpu_index();

    if (mya_atomic_load_u32(&g_kernel_lock_owner) == cpu) {
        (void)mya_atomic_add_fetch_u32(&g_kernel_lock_depth, 1u);
        return;
    }

    while (mya_atomic_test_and_set_u32(&g_kernel_lock)) {
        cpu_relax();
    }
    mya_atomic_store_u32(&g_kernel_lock_owner, cpu);
    mya_atomic_store_u32(&g_kernel_lock_depth, 1u);
}

static void kernel_lock_release(void) {
    uint32_t cpu = kernel_lock_cpu_index();
    uint32_t owner = mya_atomic_load_u32(&g_kernel_lock_owner);
    uint32_t depth;

    if (owner != cpu) {
        mya_atomic_store_u32(&g_kernel_lock_depth, 0u);
        mya_atomic_store_u32(&g_kernel_lock_owner, KERNEL_LOCK_OWNER_NONE);
        mya_atomic_clear_u32(&g_kernel_lock);
        return;
    }

    depth = mya_atomic_load_u32(&g_kernel_lock_depth);
    if (depth > 1u) {
        mya_atomic_store_u32(&g_kernel_lock_depth, depth - 1u);
        return;
    }

    mya_atomic_store_u32(&g_kernel_lock_depth, 0u);
    mya_atomic_store_u32(&g_kernel_lock_owner, KERNEL_LOCK_OWNER_NONE);
    mya_atomic_clear_u32(&g_kernel_lock);
}

static inline void io_wait(void) {
    out8(0x80u, 0u);
}

static inline uint64_t read_cr2(void) {
    uint64_t value;
    __asm__ __volatile__("mov %%cr2, %0" : "=r"(value));
    return value;
}

static inline void lidt_load(const idtr_t* idtr) {
    __asm__ __volatile__("lidt (%0)" : : "r"(idtr) : "memory");
}

static inline uint16_t read_cs(void) {
    uint16_t cs;
    __asm__ __volatile__("mov %%cs, %0" : "=r"(cs));
    return cs;
}

static void idt_set_entry(uint8_t vector, void* handler, uint16_t selector, uint8_t type_attr) {
    uint64_t addr = (uint64_t)(uintptr_t)handler;
    g_idt[vector].offset_low = (uint16_t)(addr & 0xFFFFu);
    g_idt[vector].selector = selector;
    g_idt[vector].ist = 0u;
    g_idt[vector].type_attr = type_attr;
    g_idt[vector].offset_mid = (uint16_t)((addr >> 16) & 0xFFFFu);
    g_idt[vector].offset_high = (uint32_t)((addr >> 32) & 0xFFFFFFFFu);
    g_idt[vector].zero = 0u;
}

static void pic_remap_and_set_masks(uint8_t master_mask, uint8_t slave_mask) {
    out8(0x20u, 0x11u);
    io_wait();
    out8(0xA0u, 0x11u);
    io_wait();

    out8(0x21u, 0x20u);
    io_wait();
    out8(0xA1u, 0x28u);
    io_wait();

    out8(0x21u, 0x04u);
    io_wait();
    out8(0xA1u, 0x02u);
    io_wait();

    out8(0x21u, 0x01u);
    io_wait();
    out8(0xA1u, 0x01u);
    io_wait();

    out8(0x21u, master_mask);
    out8(0xA1u, slave_mask);
}

static void pic_send_eoi(uint8_t vector) {
    if (vector >= 40u) {
        out8(0xA0u, 0x20u);
    }
    out8(0x20u, 0x20u);
}

uint64_t interrupt_dispatch(uint64_t vector, uint64_t error_code, uint64_t frame_rsp) {
    (void)error_code;

    uint64_t next_rsp = frame_rsp;
    interrupt_context_t* frame = (interrupt_context_t*)(uintptr_t)frame_rsp;
    uint8_t from_user = (frame && ((frame->cs & 0x3u) == 0x3u)) ? 1u : 0u;
    uint32_t cpu_index = kernel_lock_cpu_index();
    uint8_t scheduler_cpu = (cpu_index == 0u) ? 1u : 0u;
    uint8_t nested_kernel_irq;

    nested_kernel_irq = (!from_user && cpu_index < INTERRUPT_MAX_CPUS && g_interrupt_depth[cpu_index] > 0u) ? 1u : 0u;
    if (cpu_index < INTERRUPT_MAX_CPUS) {
        g_interrupt_depth[cpu_index]++;
    }
    kernel_lock_acquire();

    if (vector == IRQ_VECTOR_TIMER) {
        if (scheduler_cpu) {
            timer_irq_tick();
            next_rsp = scheduler_on_timer_interrupt(frame_rsp, timer_ticks(), from_user, nested_kernel_irq);
            if (next_rsp == 0) {
                next_rsp = frame_rsp;
            }
        }
    } else if (vector == IRQ_VECTOR_SMP_RESCHED) {
        /* AP scheduler entry is not enabled yet; acknowledge the IPI only. */
    } else if (vector == IRQ_VECTOR_KEYBOARD) {
        keyboard_on_irq();
    } else if (vector == 6u) {
        if (from_user && frame && scheduler_current_linux_compat()) {
            uint64_t user_base = 0u;
            uint64_t user_end = 0u;
            uint64_t rip = frame->rip;
            const uint8_t* ip = (const uint8_t*)(uintptr_t)rip;

            if (scheduler_current_user_region(&user_base, &user_end) == 0 &&
                rip >= user_base && rip + 1u < user_end &&
                ip[0] == 0x0Fu && ip[1] == 0x05u) {
                frame->rax = (uint64_t)syscall_dispatch_linux(
                    frame->rax,
                    frame->rdi,
                    frame->rsi,
                    frame->rdx,
                    frame->r10,
                    frame->r8,
                    frame->r9,
                    frame_rsp
                );
                frame->rip += 2u;
                if (scheduler_reschedule_pending()) {
                    next_rsp = scheduler_on_syscall_complete(frame_rsp, timer_ticks());
                    if (next_rsp == 0) {
                        next_rsp = frame_rsp;
                    }
                }
                goto dispatch_done;
            }
        }
        if (from_user) {
            debug_exception_frame(frame, vector, error_code);
            scheduler_kill_current(-(int32_t)(0x80u + vector));
            if (scheduler_reschedule_pending()) {
                next_rsp = scheduler_on_syscall_complete(frame_rsp, timer_ticks());
                if (next_rsp == 0) {
                    next_rsp = frame_rsp;
                }
            }
        } else {
            uint64_t rip = frame ? frame->rip : 0u;
            debug_exception_frame(frame, vector, error_code);
            panic_exception(vector, error_code, rip);
        }
    } else if (vector == 0x80u) {
        if (frame) {
            frame->rax = (uint64_t)syscall_dispatch(
                frame->rax,
                frame->rbx,
                frame->rcx,
                frame->rdx,
                frame->rsi,
                frame->rdi
            );
            if (scheduler_reschedule_pending()) {
                next_rsp = scheduler_on_syscall_complete(frame_rsp, timer_ticks());
                if (next_rsp == 0) {
                    next_rsp = frame_rsp;
                }
            }
        }
    } else if (vector == 14u) {
        uint64_t fault_addr = read_cr2();

        if (blockio_handle_page_fault(fault_addr, error_code) == 0) {
            goto dispatch_done;
        }

        if (from_user) {
#if MYAOS_DEBUG
            debug_user_page_fault(frame, fault_addr, error_code);
#endif
            scheduler_kill_current(-(int32_t)(0x80u + vector));
            if (scheduler_reschedule_pending()) {
                next_rsp = scheduler_on_syscall_complete(frame_rsp, timer_ticks());
                if (next_rsp == 0) {
                    next_rsp = frame_rsp;
                }
            }
        } else {
            uint64_t rip = frame ? frame->rip : 0u;
            debug_exception_frame(frame, vector, error_code);
            panic_exception(vector, error_code, rip);
        }
    } else if (vector < 32u) {
        if (from_user) {
            debug_exception_frame(frame, vector, error_code);
            scheduler_kill_current(-(int32_t)(0x80u + vector));
            if (scheduler_reschedule_pending()) {
                next_rsp = scheduler_on_syscall_complete(frame_rsp, timer_ticks());
                if (next_rsp == 0) {
                    next_rsp = frame_rsp;
                }
            }
        } else {
            uint64_t rip = frame ? frame->rip : 0u;
            debug_exception_frame(frame, vector, error_code);
            panic_exception(vector, error_code, rip);
        }
    }

    if (vector >= 32u && vector != 0x80u) {
        if (apic_is_enabled()) {
            apic_send_eoi();
        } else if (vector < 48u) {
            pic_send_eoi((uint8_t)vector);
        }
    }

dispatch_done:
    __asm__ __volatile__("cli" ::: "memory");
    kernel_lock_release();
    if (cpu_index < INTERRUPT_MAX_CPUS && g_interrupt_depth[cpu_index] > 0u) {
        g_interrupt_depth[cpu_index]--;
    }
    return next_rsp;
}

void interrupts_init(void) {
    uint16_t cs = read_cs();

    for (uint32_t i = 0; i < 256u; i++) {
        idt_set_entry((uint8_t)i, isr_stub_table[i], cs, 0x8Eu);
    }
    /* Trap gate keeps IRQ delivery alive during longer syscalls; the dispatcher
       prevents nested kernel-mode timer IRQs from switching contexts. */
    idt_set_entry(0x80u, isr_stub_table[0x80], cs, 0xEFu);

    idtr_t idtr;
    idtr.limit = (uint16_t)(sizeof(g_idt) - 1u);
    idtr.base = (uint64_t)(uintptr_t)&g_idt[0];
    lidt_load(&idtr);

    if (apic_init() == 0) {
        pic_remap_and_set_masks(0xFFu, 0xFFu);
        (void)ioapic_route_irq(1u, IRQ_VECTOR_KEYBOARD, 0u);
        (void)e1000_enable_msi(IRQ_VECTOR_E1000_MSI);
    } else {
        pic_remap_and_set_masks(0xFCu, 0xFFu);
    }
}

void interrupts_init_ap(void) {
    idtr_t idtr;

    idtr.limit = (uint16_t)(sizeof(g_idt) - 1u);
    idtr.base = (uint64_t)(uintptr_t)&g_idt[0];
    lidt_load(&idtr);
}

void interrupts_enable(void) {
    __asm__ __volatile__("sti");
}

void interrupts_disable(void) {
    __asm__ __volatile__("cli");
}

uint64_t interrupts_timer_ticks(void) {
    return timer_ticks();
}
