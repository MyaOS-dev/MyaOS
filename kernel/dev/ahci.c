#include "ahci.h"

#include "atomic.h"
#include "blockio.h"
#include "device.h"
#include "pci.h"
#include "paging.h"
#include "pmm.h"
#include <stddef.h>
#include <stdint.h>

#ifndef MYAOS_DEBUG
#define MYAOS_DEBUG 0
#endif

#define AHCI_PCI_CLASS_STORAGE 0x01u
#define AHCI_PCI_SUBCLASS_SATA 0x06u
#define AHCI_PCI_PROGIF_AHCI 0x01u

#define AHCI_GHC_HR 0x00000001u
#define AHCI_GHC_IE 0x00000002u
#define AHCI_GHC_AE 0x80000000u

#define AHCI_PORT_COUNT_MAX 32u
#define AHCI_PORT_CMD_HEADER_COUNT 32u
#define AHCI_PAGE_SIZE 4096u
#define AHCI_MAX_CONTROLLERS 4u
#define AHCI_MAX_PORTS 16u

#define AHCI_PORT_SIG_SATA 0x00000101u

#define AHCI_PORT_CMD_ST 0x00000001u
#define AHCI_PORT_CMD_FRE 0x00000010u
#define AHCI_PORT_CMD_FR 0x40000000u
#define AHCI_PORT_CMD_CR 0x80000000u

#define AHCI_TFD_BSY 0x80u
#define AHCI_TFD_DRQ 0x08u

#define AHCI_CMD_CFL_SHIFT 0u
#define AHCI_CMD_A 0x20u
#define AHCI_CMD_W 0x40u
#define AHCI_CMD_P 0x80u

#define AHCI_FIS_TYPE_REG_H2D 0x27u
#define AHCI_FIS_C 0x80u

#define AHCI_ATA_CMD_IDENTIFY_DEVICE 0xECu
#define AHCI_ATA_CMD_READ_DMA_EXT 0x25u
#define AHCI_ATA_CMD_WRITE_DMA_EXT 0x35u
#define AHCI_ATA_CMD_FLUSH_CACHE_EXT 0xEAu
#define AHCI_ATA_CMD_FLUSH_CACHE 0xE7u

#define AHCI_ATA_IDENTIFY_LBA48_BIT 0x0400u
#define AHCI_ATA_IDENTIFY_WORD106_BIT12 0x1000u

#define AHCI_ATA_SIGNATURE 0x00000101u

#define AHCI_MAX_SECTOR_BYTES 4096u

typedef struct __attribute__((packed)) {
    uint32_t clb;
    uint32_t clbu;
    uint32_t fb;
    uint32_t fbu;
    uint32_t is;
    uint32_t ie;
    uint32_t cmd;
    uint32_t reserved0;
    uint32_t tfd;
    uint32_t sig;
    uint32_t ssts;
    uint32_t sctl;
    uint32_t serr;
    uint32_t sact;
    uint32_t ci;
    uint32_t sntf;
    uint32_t fbs;
    uint32_t reserved1[11];
    uint32_t vendor[4];
} ahci_port_regs_t;

typedef struct __attribute__((packed)) {
    uint32_t cap;
    uint32_t ghc;
    uint32_t is;
    uint32_t pi;
    uint32_t vs;
    uint32_t ccc_ctl;
    uint32_t ccc_pts;
    uint32_t em_loc;
    uint32_t em_ctl;
    uint32_t cap2;
    uint32_t bohc;
    uint8_t reserved[0x100u - 0x2Cu];
    ahci_port_regs_t ports[AHCI_PORT_COUNT_MAX];
} ahci_hba_mem_t;

typedef struct __attribute__((packed)) {
    uint16_t flags;
    uint16_t prdtl;
    uint32_t prdbc;
    uint32_t ctba;
    uint32_t ctbau;
    uint32_t reserved[4];
} ahci_cmd_header_t;

typedef struct __attribute__((packed)) {
    uint8_t fis_type;
    uint8_t pmport;
    uint8_t command;
    uint8_t featurel;
    uint8_t lba0;
    uint8_t lba1;
    uint8_t lba2;
    uint8_t device;
    uint8_t lba3;
    uint8_t lba4;
    uint8_t lba5;
    uint8_t featureh;
    uint8_t countl;
    uint8_t counth;
    uint8_t icc;
    uint8_t control;
    uint8_t reserved[4];
} ahci_fis_h2d_t;

typedef struct __attribute__((packed)) {
    uint64_t dba;
    uint32_t reserved0;
    uint32_t dbc_i;
} ahci_prdt_entry_t;

typedef struct __attribute__((packed)) {
    uint8_t cfis[64];
    uint8_t acmd[16];
    uint8_t reserved[48];
    ahci_prdt_entry_t prdt[1];
} ahci_cmd_tbl_t;

typedef struct {
    uint8_t in_use;
    uint8_t ready;
    uint8_t pci_bus;
    uint8_t pci_slot;
    uint8_t pci_func;
    uint8_t port_no;
    uint16_t reserved0;
    uint16_t sector_bytes;
    uint16_t reserved1;
    uint64_t total_sectors;
    uint32_t read_only;
    uint64_t size_bytes;
    volatile uint8_t* hba;
    volatile ahci_port_regs_t* port;
    volatile uint32_t lock;
    ahci_cmd_header_t* cmdlist;
    ahci_cmd_tbl_t* cmdtbl;
    uint64_t cmdlist_phys;
    uint64_t cmdtbl_phys;
    uint64_t fis_phys;
    uint64_t identify_phys;
} ahci_port_ctx_t;

typedef struct {
    uint8_t in_use;
    uint8_t ready;
    uint8_t pci_bus;
    uint8_t pci_slot;
    uint8_t pci_func;
    uint8_t reserved0;
    uint16_t reserved1;
    uint32_t port_mask;
    volatile ahci_hba_mem_t* hba;
} ahci_ctrl_t;

static ahci_ctrl_t g_ctrls[AHCI_MAX_CONTROLLERS];
static ahci_port_ctx_t g_ports[AHCI_MAX_PORTS];
static uint32_t g_ctrl_count;
static uint32_t g_port_count;

#if MYAOS_DEBUG
static void ahci_dbg_putc(char c) {
    __asm__ __volatile__("outb %0, $0xe9" : : "a"(c));
}

static void ahci_dbg_puts(const char* s) {
    while (s && *s) {
        ahci_dbg_putc(*s++);
    }
}

static void ahci_dbg_hex32(uint32_t value) {
    static const char hex[] = "0123456789abcdef";
    for (int shift = 28; shift >= 0; shift -= 4) {
        ahci_dbg_putc(hex[(value >> (uint32_t)shift) & 0xFu]);
    }
}

static void ahci_dbg_u32(uint32_t value) {
    char rev[10];
    uint32_t n = 0u;

    do {
        rev[n++] = (char)('0' + (value % 10u));
        value /= 10u;
    } while (value && n < (uint32_t)sizeof(rev));

    while (n > 0u) {
        ahci_dbg_putc(rev[--n]);
    }
}

static void ahci_dbg_port_fail(uint32_t port_no, const char* reason, uint32_t value) {
    ahci_dbg_puts("[ahci p");
    ahci_dbg_u32(port_no);
    ahci_dbg_putc(' ');
    ahci_dbg_puts(reason);
    ahci_dbg_putc('=');
    ahci_dbg_hex32(value);
    ahci_dbg_puts("]\n");
}
#else
static void ahci_dbg_port_fail(uint32_t port_no, const char* reason, uint32_t value) {
    (void)port_no;
    (void)reason;
    (void)value;
}
#endif

static void mem_zero(void* ptr, size_t size) {
    uint8_t* out = (uint8_t*)ptr;
    for (size_t i = 0; i < size; i++) {
        out[i] = 0u;
    }
}

static void mem_copy(void* dst, const void* src, size_t size) {
    uint8_t* out = (uint8_t*)dst;
    const uint8_t* in = (const uint8_t*)src;
    for (size_t i = 0; i < size; i++) {
        out[i] = in[i];
    }
}

static void cpu_relax(void) {
    __asm__ __volatile__("pause");
}

static uint64_t align_up(uint64_t v, uint64_t a) {
    return (v + a - 1ULL) & ~(a - 1ULL);
}

static uint32_t mmio_read32(volatile void* base, uint32_t off) {
    volatile uint32_t* ptr = (volatile uint32_t*)(uintptr_t)((volatile uint8_t*)base + off);
    return *ptr;
}

static void mmio_write32(volatile void* base, uint32_t off, uint32_t value) {
    volatile uint32_t* ptr = (volatile uint32_t*)(uintptr_t)((volatile uint8_t*)base + off);
    *ptr = value;
}

static uint64_t mmio_read64(volatile void* base, uint32_t off) {
    uint64_t low = (uint64_t)mmio_read32(base, off);
    uint64_t high = (uint64_t)mmio_read32(base, (uint32_t)(off + 4u));
    return low | (high << 32);
}

static void mmio_write64(volatile void* base, uint32_t off, uint64_t value) {
    mmio_write32(base, off, (uint32_t)(value & 0xFFFFFFFFu));
    mmio_write32(base, (uint32_t)(off + 4u), (uint32_t)(value >> 32));
}

static int ctrl_lock_try_enter(volatile uint32_t* lock) {
    while (mya_atomic_test_and_set_u32(lock)) {
        cpu_relax();
    }
    return 0;
}

static void ctrl_lock_leave(volatile uint32_t* lock) {
    mya_atomic_clear_u32(lock);
}

static void port_lock_enter(ahci_port_ctx_t* port) {
    if (!port) {
        return;
    }
    ctrl_lock_try_enter(&port->lock);
}

static void port_lock_leave(ahci_port_ctx_t* port) {
    if (!port) {
        return;
    }
    ctrl_lock_leave(&port->lock);
}

static int wait_port_idle(ahci_port_ctx_t* port) {
    for (uint32_t i = 0u; i < 1000000u; i++) {
        uint32_t cmd = mmio_read32(port->port, 0x18u);
        if ((cmd & (AHCI_PORT_CMD_CR | AHCI_PORT_CMD_FR)) == 0u) {
            return 0;
        }
        cpu_relax();
    }
    return -1;
}

static int stop_port(ahci_port_ctx_t* port) {
    uint32_t cmd = mmio_read32(port->port, 0x18u);
    cmd &= ~(AHCI_PORT_CMD_ST | AHCI_PORT_CMD_FRE);
    mmio_write32(port->port, 0x18u, cmd);
    return wait_port_idle(port);
}

static int start_port(ahci_port_ctx_t* port) {
    uint32_t cmd = mmio_read32(port->port, 0x18u);
    cmd |= AHCI_PORT_CMD_FRE;
    mmio_write32(port->port, 0x18u, cmd);
    cmd |= AHCI_PORT_CMD_ST;
    mmio_write32(port->port, 0x18u, cmd);
    for (uint32_t i = 0u; i < 100000u; i++) {
        uint32_t next = mmio_read32(port->port, 0x18u);
        if ((next & (AHCI_PORT_CMD_CR | AHCI_PORT_CMD_FR)) == (AHCI_PORT_CMD_CR | AHCI_PORT_CMD_FR)) {
            return 0;
        }
        cpu_relax();
    }
    return 0;
}

static int ahci_wait_clear(volatile uint32_t* reg, uint32_t mask) {
    for (uint32_t i = 0u; i < 1000000u; i++) {
        if ((*reg & mask) == 0u) {
            return 0;
        }
        cpu_relax();
    }
    return -1;
}

static int ahci_issue_command(ahci_port_ctx_t* port, uint8_t read_or_write, uint64_t lba, uint32_t sector_count, void* buffer) {
    ahci_cmd_header_t* hdr;
    ahci_cmd_tbl_t* tbl;
    ahci_fis_h2d_t* fis;
    uint32_t ci_mask;
    uint32_t dbc;
    uint32_t timeout;

    if (!port || !port->ready || !buffer || sector_count == 0u) {
        return -1;
    }
    if (port->sector_bytes == 0u || (AHCI_PAGE_SIZE % port->sector_bytes) != 0u) {
        return -1;
    }

    port_lock_enter(port);
    mmio_write32(port->port, 0x10u, 0xFFFFFFFFu);
    for (uint32_t i = 0u; i < 1000000u; i++) {
        uint32_t tfd = mmio_read32(port->port, 0x20u);
        if ((tfd & (AHCI_TFD_BSY | AHCI_TFD_DRQ)) == 0u) {
            break;
        }
        if (i == 999999u) {
            port_lock_leave(port);
            return -1;
        }
        cpu_relax();
    }

    hdr = &port->cmdlist[0];
    tbl = port->cmdtbl;
    fis = (ahci_fis_h2d_t*)&tbl->cfis[0];

    mem_zero(hdr, sizeof(*hdr));
    mem_zero(tbl, sizeof(*tbl));

    hdr->flags = (uint8_t)((5u << AHCI_CMD_CFL_SHIFT) | (read_or_write ? AHCI_CMD_W : 0u));
    hdr->prdtl = 1u;
    hdr->ctba = (uint32_t)(port->cmdtbl_phys & 0xFFFFFFFFu);
    hdr->ctbau = (uint32_t)(port->cmdtbl_phys >> 32);

    fis->fis_type = AHCI_FIS_TYPE_REG_H2D;
    fis->pmport = AHCI_FIS_C;
    fis->command = read_or_write ? AHCI_ATA_CMD_WRITE_DMA_EXT : AHCI_ATA_CMD_READ_DMA_EXT;
    fis->device = 0x40u;
    fis->lba0 = (uint8_t)(lba & 0xFFu);
    fis->lba1 = (uint8_t)((lba >> 8) & 0xFFu);
    fis->lba2 = (uint8_t)((lba >> 16) & 0xFFu);
    fis->lba3 = (uint8_t)((lba >> 24) & 0xFFu);
    fis->lba4 = (uint8_t)((lba >> 32) & 0xFFu);
    fis->lba5 = (uint8_t)((lba >> 40) & 0xFFu);
    fis->countl = (uint8_t)(sector_count & 0xFFu);
    fis->counth = (uint8_t)((sector_count >> 8) & 0xFFu);

    dbc = sector_count * (uint32_t)port->sector_bytes;
    if (dbc == 0u) {
        return -1;
    }
    tbl->prdt[0].dba = paging_ptr_to_phys(buffer);
    tbl->prdt[0].reserved0 = 0u;
    tbl->prdt[0].dbc_i = ((dbc - 1u) & 0x3FFFFFu) | 0x80000000u;

    mya_atomic_fence();
    ci_mask = 1u;
    mmio_write32(port->port, 0x38u, ci_mask);

    timeout = 0u;
    while (timeout++ < 1000000u) {
        uint32_t ci = mmio_read32(port->port, 0x38u);
        uint32_t is = mmio_read32(port->port, 0x10u);

        if ((is & 0x40000000u) != 0u) {
            port_lock_leave(port);
            return -1;
        }
        if ((ci & ci_mask) == 0u) {
            port_lock_leave(port);
            return 0;
        }
        cpu_relax();
    }

    port_lock_leave(port);
    return -1;
}

static int ahci_identify(ahci_port_ctx_t* port, void* out_buf) {
    ahci_cmd_header_t* hdr;
    ahci_cmd_tbl_t* tbl;
    ahci_fis_h2d_t* fis;

    if (!port || !out_buf) {
        return -1;
    }

    port_lock_enter(port);
    mmio_write32(port->port, 0x10u, 0xFFFFFFFFu);
    hdr = &port->cmdlist[0];
    tbl = port->cmdtbl;
    fis = (ahci_fis_h2d_t*)&tbl->cfis[0];
    mem_zero(hdr, sizeof(*hdr));
    mem_zero(tbl, sizeof(*tbl));

    hdr->flags = (uint8_t)(5u << AHCI_CMD_CFL_SHIFT);
    hdr->prdtl = 1u;
    hdr->ctba = (uint32_t)(port->cmdtbl_phys & 0xFFFFFFFFu);
    hdr->ctbau = (uint32_t)(port->cmdtbl_phys >> 32);

    fis->fis_type = AHCI_FIS_TYPE_REG_H2D;
    fis->pmport = AHCI_FIS_C;
    fis->command = AHCI_ATA_CMD_IDENTIFY_DEVICE;
    fis->device = 0x40u;

    tbl->prdt[0].dba = paging_ptr_to_phys(out_buf);
    tbl->prdt[0].reserved0 = 0u;
    tbl->prdt[0].dbc_i = ((512u - 1u) & 0x3FFFFFu) | 0x80000000u;

    mya_atomic_fence();
    mmio_write32(port->port, 0x38u, 0x1u);
    for (uint32_t i = 0u; i < 1000000u; i++) {
        uint32_t ci = mmio_read32(port->port, 0x38u);
        uint32_t is = mmio_read32(port->port, 0x10u);
        if ((is & 0x40000000u) != 0u) {
            port_lock_leave(port);
            return -1;
        }
        if ((ci & 0x1u) == 0u) {
            port_lock_leave(port);
            return 0;
        }
        cpu_relax();
    }
    port_lock_leave(port);
    return -1;
}

static int ahci_flush(ahci_port_ctx_t* port) {
    ahci_cmd_header_t* hdr;
    ahci_cmd_tbl_t* tbl;
    ahci_fis_h2d_t* fis;
    uint8_t cmd;

    if (!port || !port->ready) {
        return -1;
    }

    port_lock_enter(port);
    mmio_write32(port->port, 0x10u, 0xFFFFFFFFu);
    hdr = &port->cmdlist[0];
    tbl = port->cmdtbl;
    fis = (ahci_fis_h2d_t*)&tbl->cfis[0];
    mem_zero(hdr, sizeof(*hdr));
    mem_zero(tbl, sizeof(*tbl));

    hdr->flags = (uint8_t)(5u << AHCI_CMD_CFL_SHIFT);
    hdr->prdtl = 0u;
    hdr->ctba = (uint32_t)(port->cmdtbl_phys & 0xFFFFFFFFu);
    hdr->ctbau = (uint32_t)(port->cmdtbl_phys >> 32);

    fis->fis_type = AHCI_FIS_TYPE_REG_H2D;
    fis->pmport = AHCI_FIS_C;
    cmd = (port->sector_bytes == 512u) ? AHCI_ATA_CMD_FLUSH_CACHE : AHCI_ATA_CMD_FLUSH_CACHE_EXT;
    fis->command = cmd;
    fis->device = 0x40u;

    mya_atomic_fence();
    mmio_write32(port->port, 0x38u, 0x1u);
    for (uint32_t i = 0u; i < 1000000u; i++) {
        uint32_t ci = mmio_read32(port->port, 0x38u);
        if ((mmio_read32(port->port, 0x10u) & 0x40000000u) != 0u) {
            port_lock_leave(port);
            return -1;
        }
        if ((ci & 0x1u) == 0u) {
            port_lock_leave(port);
            return 0;
        }
        cpu_relax();
    }
    port_lock_leave(port);
    return -1;
}

typedef struct {
    int16_t ready;
    int16_t port_index;
    uint32_t reserved0;
    ahci_port_ctx_t* port;
} ahci_backend_ctx_t;

static int ahci_read_page(void* ctx, uint64_t page_index, void* out_page);
static int ahci_write_page(void* ctx, uint64_t page_index, const void* in_page);
static int ahci_flush_page(void* ctx);

static const blockio_backend_ops_t g_ahci_backend_ops = {
    .read_page = ahci_read_page,
    .write_page = ahci_write_page,
    .flush = ahci_flush_page,
};

static int ahci_read_page(void* ctx, uint64_t page_index, void* out_page) {
    ahci_backend_ctx_t* backend = (ahci_backend_ctx_t*)ctx;
    ahci_port_ctx_t* port;
    uint64_t offset_bytes;
    uint64_t remaining_bytes;
    uint64_t transfer_bytes;
    uint64_t lba;
    uint32_t sectors;

    if (!backend || !backend->ready || !out_page) {
        return -1;
    }
    port = backend->port;
    if (!port || !port->ready || port->sector_bytes == 0u) {
        return -1;
    }
    if ((AHCI_PAGE_SIZE % port->sector_bytes) != 0u) {
        return -1;
    }

    offset_bytes = page_index * (uint64_t)AHCI_PAGE_SIZE;
    if (offset_bytes >= port->size_bytes) {
        mem_zero(out_page, AHCI_PAGE_SIZE);
        return 0;
    }

    remaining_bytes = port->size_bytes - offset_bytes;
    transfer_bytes = remaining_bytes < AHCI_PAGE_SIZE ? remaining_bytes : AHCI_PAGE_SIZE;
    if ((transfer_bytes % port->sector_bytes) != 0u) {
        return -1;
    }

    sectors = (uint32_t)(transfer_bytes / port->sector_bytes);
    if (sectors == 0u) {
        mem_zero(out_page, AHCI_PAGE_SIZE);
        return 0;
    }

    lba = offset_bytes / (uint64_t)port->sector_bytes;
    return ahci_issue_command(port, 0u, lba, sectors, out_page);
}

static int ahci_write_page(void* ctx, uint64_t page_index, const void* in_page) {
    ahci_backend_ctx_t* backend = (ahci_backend_ctx_t*)ctx;
    ahci_port_ctx_t* port;
    uint64_t offset_bytes;
    uint64_t remaining_bytes;
    uint64_t transfer_bytes;
    uint64_t lba;
    uint32_t sectors;

    if (!backend || !backend->ready || !in_page) {
        return -1;
    }
    port = backend->port;
    if (!port || !port->ready || port->sector_bytes == 0u) {
        return -1;
    }
    if ((AHCI_PAGE_SIZE % port->sector_bytes) != 0u) {
        return -1;
    }

    offset_bytes = page_index * (uint64_t)AHCI_PAGE_SIZE;
    if (offset_bytes >= port->size_bytes) {
        return -1;
    }

    remaining_bytes = port->size_bytes - offset_bytes;
    transfer_bytes = remaining_bytes < AHCI_PAGE_SIZE ? remaining_bytes : AHCI_PAGE_SIZE;
    if ((transfer_bytes % port->sector_bytes) != 0u) {
        return -1;
    }

    sectors = (uint32_t)(transfer_bytes / port->sector_bytes);
    if (sectors == 0u) {
        return -1;
    }

    lba = offset_bytes / (uint64_t)port->sector_bytes;
    return ahci_issue_command(port, 1u, lba, sectors, (void*)in_page);
}

static int ahci_flush_page(void* ctx) {
    ahci_backend_ctx_t* backend = (ahci_backend_ctx_t*)ctx;
    if (!backend || !backend->ready || !backend->port) {
        return -1;
    }
    return ahci_flush(backend->port);
}

static int register_port_disk(ahci_port_ctx_t* port) {
    ahci_backend_ctx_t* backend;
    uint64_t backend_phys;
    uint32_t disk_id;

    if (!port || !port->ready || port->sector_bytes == 0u || port->size_bytes == 0u) {
        return -1;
    }

    if (g_port_count >= AHCI_MAX_PORTS) {
        return -1;
    }

    backend_phys = pmm_alloc_page();
    if (backend_phys == 0u) {
        return -1;
    }
    backend = (ahci_backend_ctx_t*)paging_phys_to_ptr(backend_phys);
    if (!backend) {
        pmm_free_page(backend_phys);
        return -1;
    }
    mem_zero(backend, sizeof(*backend));
    backend->ready = 1;
    backend->port_index = (int16_t)port->port_no;
    backend->port = port;

    if (blockio_register_window_disk(
            "storage.ahci",
            &g_ahci_backend_ops,
            backend,
        port->size_bytes,
        port->sector_bytes,
        0u,
        port->total_sectors,
        0u,
        port->read_only,
        &disk_id
        ) != 0) {
        pmm_free_page(backend_phys);
        return -1;
    }
    g_port_count++;
    (void)disk_id;
    return 0;
}

static int init_port(ahci_ctrl_t* ctrl, ahci_port_ctx_t* port, uint32_t port_no, uint16_t device_id) {
    uint32_t ssts;
    uint32_t sig;
    uint64_t clb_phys;
    uint64_t fb_phys;
    uint64_t ctbl_phys;
    uint64_t id_phys;
    uint16_t* id_words;
    uint32_t sector_bytes;
    uint64_t total_sectors;
    uint64_t size_bytes;

    (void)device_id;
    if (!ctrl || !port || port_no >= AHCI_PORT_COUNT_MAX) {
        return -1;
    }

    ssts = mmio_read32(&ctrl->hba->ports[port_no], 0x28u);
    if ((ssts & 0x0Fu) != 0x03u) {
        ahci_dbg_port_fail(port_no, "ssts", ssts);
        return -1;
    }

    sig = mmio_read32(&ctrl->hba->ports[port_no], 0x24u);
    if (sig != AHCI_ATA_SIGNATURE) {
        ahci_dbg_port_fail(port_no, "sig", sig);
        return -1;
    }

    mem_zero(port, sizeof(*port));
    port->in_use = 1u;
    port->ready = 0u;
    port->pci_bus = ctrl->pci_bus;
    port->pci_slot = ctrl->pci_slot;
    port->pci_func = ctrl->pci_func;
    port->port_no = (uint8_t)port_no;
    port->hba = (volatile uint8_t*)ctrl->hba;
    port->port = &ctrl->hba->ports[port_no];
    port->lock = 0u;

    clb_phys = pmm_alloc_page();
    fb_phys = pmm_alloc_page();
    ctbl_phys = pmm_alloc_page();
    id_phys = pmm_alloc_page();
    if (clb_phys == 0u || fb_phys == 0u || ctbl_phys == 0u || id_phys == 0u) {
        if (clb_phys) pmm_free_page(clb_phys);
        if (fb_phys) pmm_free_page(fb_phys);
        if (ctbl_phys) pmm_free_page(ctbl_phys);
        if (id_phys) pmm_free_page(id_phys);
        return -1;
    }

    port->cmdlist_phys = clb_phys;
    port->fis_phys = fb_phys;
    port->cmdtbl_phys = ctbl_phys;
    port->identify_phys = id_phys;
    port->cmdlist = (ahci_cmd_header_t*)paging_phys_to_ptr(clb_phys);
    port->cmdtbl = (ahci_cmd_tbl_t*)paging_phys_to_ptr(ctbl_phys);
    if (!port->cmdlist || !port->cmdtbl) {
        pmm_free_page(clb_phys);
        pmm_free_page(fb_phys);
        pmm_free_page(ctbl_phys);
        pmm_free_page(id_phys);
        return -1;
    }
    mem_zero(port->cmdlist, AHCI_PAGE_SIZE);
    mem_zero(paging_phys_to_ptr(fb_phys), AHCI_PAGE_SIZE);
    mem_zero(port->cmdtbl, AHCI_PAGE_SIZE);
    mem_zero(paging_phys_to_ptr(id_phys), AHCI_PAGE_SIZE);

    stop_port(port);

    mmio_write64(port->hba, (uint32_t)(0x100u + port_no * 0x80u + 0x00u), port->cmdlist_phys);
    mmio_write64(port->hba, (uint32_t)(0x100u + port_no * 0x80u + 0x08u), port->fis_phys);

    mmio_write32(port->port, 0x30u, 0xFFFFFFFFu);
    mmio_write32(port->port, 0x10u, 0xFFFFFFFFu);

    if (start_port(port) != 0) {
        ahci_dbg_port_fail(port_no, "start", 0u);
        pmm_free_page(clb_phys);
        pmm_free_page(fb_phys);
        pmm_free_page(ctbl_phys);
        pmm_free_page(id_phys);
        return -1;
    }

    if (ahci_identify(port, paging_phys_to_ptr(port->identify_phys)) != 0) {
        ahci_dbg_port_fail(port_no, "ident", mmio_read32(port->port, 0x10u));
        pmm_free_page(clb_phys);
        pmm_free_page(fb_phys);
        pmm_free_page(ctbl_phys);
        pmm_free_page(id_phys);
        return -1;
    }

    id_words = (uint16_t*)paging_phys_to_ptr(port->identify_phys);
    if ((id_words[83] & AHCI_ATA_IDENTIFY_LBA48_BIT) != 0u) {
        total_sectors = (uint64_t)id_words[100] |
                        ((uint64_t)id_words[101] << 16) |
                        ((uint64_t)id_words[102] << 32) |
                        ((uint64_t)id_words[103] << 48);
    } else {
        total_sectors = (uint64_t)id_words[60] | ((uint64_t)id_words[61] << 16);
    }

    sector_bytes = 512u;
    if ((id_words[106] & AHCI_ATA_IDENTIFY_WORD106_BIT12) != 0u) {
        uint32_t words_per_sector = (uint32_t)id_words[117] | ((uint32_t)id_words[118] << 16);
        if (words_per_sector != 0u) {
            sector_bytes = words_per_sector * 2u;
        }
    }

    if (sector_bytes == 0u || sector_bytes > AHCI_MAX_SECTOR_BYTES || (AHCI_PAGE_SIZE % sector_bytes) != 0u) {
        ahci_dbg_port_fail(port_no, "sect", sector_bytes);
        pmm_free_page(clb_phys);
        pmm_free_page(fb_phys);
        pmm_free_page(ctbl_phys);
        pmm_free_page(id_phys);
        return -1;
    }
    if (total_sectors == 0u) {
        ahci_dbg_port_fail(port_no, "total", 0u);
        pmm_free_page(clb_phys);
        pmm_free_page(fb_phys);
        pmm_free_page(ctbl_phys);
        pmm_free_page(id_phys);
        return -1;
    }

    port->sector_bytes = (uint16_t)sector_bytes;
    port->total_sectors = total_sectors;
    size_bytes = total_sectors * (uint64_t)sector_bytes;
    port->size_bytes = size_bytes;
    port->read_only = 0u;

    port->ready = 1u;
    if (register_port_disk(port) != 0) {
        ahci_dbg_port_fail(port_no, "reg", 0u);
        port->ready = 0u;
        pmm_free_page(clb_phys);
        pmm_free_page(fb_phys);
        pmm_free_page(ctbl_phys);
        pmm_free_page(id_phys);
        return -1;
    }
    return 0;
}

static int supports_ahci_device(uint8_t bus, uint8_t slot, uint8_t func) {
    pci_device_info_t info;

    if (pci_get_device_info(bus, slot, func, &info) != 0) {
        return 0;
    }
    return info.class_code == AHCI_PCI_CLASS_STORAGE &&
           info.subclass == AHCI_PCI_SUBCLASS_SATA &&
           info.prog_if == AHCI_PCI_PROGIF_AHCI;
}

uint32_t ahci_controller_count(void) {
    return g_ctrl_count;
}

uint32_t ahci_port_count(void) {
    return g_port_count;
}

int ahci_init(void) {
    pci_device_info_t entries[128];
    uint32_t count = 0u;
    uint32_t registered = 0u;

    if (pci_scan_devices(entries, (uint32_t)(sizeof(entries) / sizeof(entries[0])), &count) < 0) {
        return -1;
    }

    for (uint32_t i = 0u; i < count && g_ctrl_count < AHCI_MAX_CONTROLLERS; i++) {
        ahci_ctrl_t* ctrl;
        uint32_t bar5;
        uint64_t abar;
        uint32_t pi;

        if (!supports_ahci_device(entries[i].bus, entries[i].slot, entries[i].func)) {
            continue;
        }

        bar5 = pci_config_read32(entries[i].bus, entries[i].slot, entries[i].func, 0x24u);
        if ((bar5 & 0x1u) != 0u) {
            continue;
        }
        abar = (uint64_t)(bar5 & 0xFFFFFFF0u);
        if (((bar5 >> 1) & 0x3u) == 0x2u) {
            abar |= ((uint64_t)pci_config_read32(entries[i].bus, entries[i].slot, entries[i].func, 0x28u) << 32);
        }
        if (abar == 0u) {
            continue;
        }

        pci_config_write16(entries[i].bus, entries[i].slot, entries[i].func, 0x04u, (uint16_t)(pci_config_read16(entries[i].bus, entries[i].slot, entries[i].func, 0x04u) | 0x0006u));

        ctrl = &g_ctrls[g_ctrl_count];
        mem_zero(ctrl, sizeof(*ctrl));
        ctrl->in_use = 1u;
        ctrl->ready = 1u;
        ctrl->pci_bus = entries[i].bus;
        ctrl->pci_slot = entries[i].slot;
        ctrl->pci_func = entries[i].func;
        ctrl->hba = (volatile ahci_hba_mem_t*)paging_phys_to_ptr(abar);
        if (!ctrl->hba) {
            continue;
        }

        mmio_write32(ctrl->hba, 0x04u, mmio_read32(ctrl->hba, 0x04u) | AHCI_GHC_AE);
        pi = mmio_read32(ctrl->hba, 0x0Cu);
        ctrl->port_mask = pi;
        ahci_dbg_port_fail(entries[i].slot, "pi", pi);

        for (uint32_t port_no = 0u; port_no < AHCI_PORT_COUNT_MAX; port_no++) {
            if ((pi & (1u << port_no)) == 0u) {
                continue;
            }
            if (g_port_count >= AHCI_MAX_PORTS) {
                continue;
            }

            (void)init_port(ctrl, &g_ports[g_port_count], port_no, entries[i].device_id);
        }

        g_ctrl_count++;
        registered++;
    }

    return registered > 0u ? 0 : -1;
}
