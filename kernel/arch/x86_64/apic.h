#ifndef APIC_X86_64_H
#define APIC_X86_64_H

#include "boot.h"
#include <stdint.h>

void apic_set_boot_info(const boot_info_t* boot);
int apic_init(void);
int apic_is_enabled(void);
uint8_t apic_local_id(void);
uint32_t apic_current_cpu_index(void);
uint32_t apic_cpu_count(void);
uint32_t apic_online_cpu_count(void);
void apic_send_eoi(void);
int apic_send_ipi_all_others(uint8_t vector);
int apic_timer_start(uint32_t hz, uint8_t vector, uint32_t* out_actual_hz);
int ioapic_is_present(void);
int ioapic_route_irq(uint8_t irq, uint8_t vector, uint8_t masked);

#endif
