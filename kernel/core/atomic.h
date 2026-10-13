#ifndef ATOMIC_H
#define ATOMIC_H

#include <stdint.h>

void mya_atomic_fence(void);
uint32_t mya_atomic_load_u32(volatile uint32_t* ptr);
void mya_atomic_store_u32(volatile uint32_t* ptr, uint32_t value);
uint32_t mya_atomic_fetch_add_u32(volatile uint32_t* ptr, uint32_t value);
uint32_t mya_atomic_add_fetch_u32(volatile uint32_t* ptr, uint32_t value);
uint32_t mya_atomic_test_and_set_u32(volatile uint32_t* ptr);
void mya_atomic_clear_u32(volatile uint32_t* ptr);
uint8_t mya_atomic_compare_exchange_u8(volatile uint8_t* ptr, uint8_t* expected, uint8_t desired);

#endif
