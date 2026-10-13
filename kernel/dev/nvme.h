#ifndef NVME_H
#define NVME_H

#include <stdint.h>

int nvme_init(void);
uint32_t nvme_controller_count(void);
uint32_t nvme_namespace_count(void);

#endif
