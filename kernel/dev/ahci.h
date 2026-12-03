#ifndef AHCI_H
#define AHCI_H

#include <stdint.h>

int ahci_init(void);
uint32_t ahci_controller_count(void);
uint32_t ahci_port_count(void);

#endif
