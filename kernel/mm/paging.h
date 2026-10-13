#ifndef PAGING_H
#define PAGING_H

#include "boot.h"
#include <stdint.h>

typedef struct {
    uint64_t mapped_bytes;
    uint64_t table_pages;
    uint64_t cr3;
} paging_stats_t;

int paging_init(const boot_info_t* boot);
uint64_t paging_kernel_cr3(void);
uint64_t paging_current_cr3(void);
int paging_switch_to(uint64_t cr3);
int paging_space_create(uint64_t* out_cr3);
void paging_space_destroy(uint64_t cr3);
int paging_alloc_user_range(uint64_t virt_addr, uint64_t size, uint8_t writable);
int paging_alloc_user_range_prot(uint64_t virt_addr, uint64_t size, uint8_t writable, uint8_t executable);
int paging_protect_user_range(uint64_t virt_addr, uint64_t size, uint8_t writable, uint8_t executable);
int paging_user_page_info(uint64_t virt_addr, uint8_t* out_present, uint8_t* out_writable, uint8_t* out_executable);
void paging_free_user_range(uint64_t virt_addr, uint64_t size);
int paging_user_range_accessible(uint64_t virt_addr, uint64_t size, uint8_t writable);
int paging_kernel_reserve_window(uint64_t virt_addr, uint64_t size);
int paging_kernel_map_page(uint64_t virt_addr, uint64_t phys_addr, uint8_t writable);
int paging_kernel_unmap_page(uint64_t virt_addr);
int paging_kernel_set_page_writable(uint64_t virt_addr, uint8_t writable);
int paging_kernel_page_info(
    uint64_t virt_addr,
    uint64_t* out_phys_addr,
    uint8_t* out_present,
    uint8_t* out_writable
);
uint64_t paging_virt_to_phys(uint64_t virt_addr);
uint64_t paging_phys_to_virt(uint64_t phys_addr);
void* paging_phys_to_ptr(uint64_t phys_addr);
uint64_t paging_ptr_to_phys(const void* virt_ptr);
void paging_get_stats(paging_stats_t* out);

#endif
