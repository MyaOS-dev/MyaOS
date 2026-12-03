#ifndef APIC_PORTABLE_H
#define APIC_PORTABLE_H

#include "boot.h"
#include <stdint.h>

static inline void apic_set_boot_info(const boot_info_t* boot) { (void)boot; }
static inline int apic_init(void) { return -1; }
static inline int apic_is_enabled(void) { return 0; }
static inline uint8_t apic_local_id(void) { return 0u; }
static inline uint32_t apic_current_cpu_index(void) { return 0u; }
static inline uint32_t apic_cpu_count(void) { return 1u; }
static inline uint32_t apic_online_cpu_count(void) { return 1u; }
static inline void apic_send_eoi(void) {}
static inline int apic_send_ipi_all_others(uint8_t vector) {
    (void)vector;
    return -1;
}
static inline int apic_timer_start(uint32_t hz, uint8_t vector, uint32_t* out_actual_hz) {
    (void)hz;
    (void)vector;
    if (out_actual_hz) {
        *out_actual_hz = 0u;
    }
    return -1;
}
static inline int ioapic_is_present(void) { return 0; }
static inline int ioapic_route_irq(uint8_t irq, uint8_t vector, uint8_t masked) {
    (void)irq;
    (void)vector;
    (void)masked;
    return -1;
}

#endif
