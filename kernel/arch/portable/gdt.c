#include "gdt.h"

void gdt_init(void) {}
void gdt_init_ap(void) {}

void gdt_set_kernel_stack(uint64_t rsp0) {
    (void)rsp0;
}

uint16_t gdt_kernel_code_selector(void) {
    return 0x08u;
}

uint16_t gdt_kernel_data_selector(void) {
    return 0x10u;
}

uint16_t gdt_user_code_selector(void) {
    return 0x1Bu;
}

uint16_t gdt_user_data_selector(void) {
    return 0x23u;
}
