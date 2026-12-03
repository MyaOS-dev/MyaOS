#include "blockio.h"
#include "ahci.h"
#include "device.h"
#include "heap.h"
#include "paging.h"
#include "pmm.h"
#include "nvme.h"
#include <stddef.h>
#include <stdint.h>

typedef uint64_t efi_status_t;
typedef uint64_t efi_lba_t;

typedef struct efi_block_io_protocol efi_block_io_protocol_t;

typedef efi_status_t (__attribute__((ms_abi)) *efi_block_write_blocks_t)(
    efi_block_io_protocol_t* this_ptr,
    uint32_t media_id,
    efi_lba_t lba,
    uint64_t buffer_size,
    void* buffer
);

typedef efi_status_t (__attribute__((ms_abi)) *efi_block_flush_blocks_t)(
    efi_block_io_protocol_t* this_ptr
);

struct efi_block_io_protocol {
    uint64_t revision;
    void* media;
    void* reset;
    void* read_blocks;
    efi_block_write_blocks_t write_blocks;
    efi_block_flush_blocks_t flush_blocks;
};

typedef struct {
    const blockio_disk_t* disk;
} blockio_device_ctx_t;

typedef struct {
    uint8_t used;
    uint8_t dirty;
    uint8_t writable;
    uint8_t reserved0;
    uint32_t reserved1;
    uint32_t disk_id;
    uint32_t reserved2;
    uint64_t page_index;
    uint64_t phys;
} blockio_page_cache_entry_t;

/* Runtime hot-plug can add RAM-backed disks beyond firmware-provided entries. */
#define BLOCKIO_MAX_DISKS 8u
#define BLOCKIO_DEFAULT_BLOCK_SIZE 512u
#define BLOCKIO_PAGE_SIZE 4096ULL
#define BLOCKIO_WINDOW_BASE 0xFFFF800000000000ULL
#define BLOCKIO_WINDOW_SLOT_SIZE (512ULL * 1024ULL * 1024ULL * 1024ULL)
#define BLOCKIO_WINDOW_MAX_SLOTS 128u
#define BLOCKIO_PAGE_CACHE_SLOTS 4096u
#define BLOCKIO_HOTPLUG_MAX_BYTES (512ULL * 1024ULL * 1024ULL)

static blockio_disk_t g_blockio_disks[BLOCKIO_MAX_DISKS];
static blockio_device_ctx_t g_blockio_ctx[BLOCKIO_MAX_DISKS];
static blockio_page_cache_entry_t g_blockio_page_cache[BLOCKIO_PAGE_CACHE_SLOTS];
static uint8_t g_blockio_io_page[BLOCKIO_PAGE_SIZE];
static uint32_t g_blockio_disk_count;
static uint32_t g_blockio_window_next_slot;

#if MYAOS_DEBUG
static void blockio_dbg_putc(char c) {
    __asm__ __volatile__("outb %0, $0xe9" : : "a"(c));
}

static void blockio_dbg_puts(const char* s) {
    while (s && *s) {
        blockio_dbg_putc(*s++);
    }
}

static void blockio_dbg_u32(uint32_t value) {
    char rev[10];
    uint32_t n = 0u;

    do {
        rev[n++] = (char)('0' + (value % 10u));
        value /= 10u;
    } while (value && n < (uint32_t)sizeof(rev));

    while (n > 0u) {
        blockio_dbg_putc(rev[--n]);
    }
}

static void blockio_dbg_i32(int value) {
    if (value < 0) {
        blockio_dbg_putc('-');
        blockio_dbg_u32((uint32_t)(-value));
        return;
    }
    blockio_dbg_u32((uint32_t)value);
}

static void blockio_dbg_state(const char* label, int rc) {
    blockio_dbg_puts("[bio ");
    blockio_dbg_puts(label);
    blockio_dbg_puts(" rc=");
    blockio_dbg_i32(rc);
    blockio_dbg_puts(" disks=");
    blockio_dbg_u32(g_blockio_disk_count);
    blockio_dbg_puts("]\n");
}
#else
static void blockio_dbg_state(const char* label, int rc) {
    (void)label;
    (void)rc;
}
#endif

static void str_copy(char* dst, const char* src, size_t dst_size) {
    size_t i = 0;

    if (dst_size == 0) {
        return;
    }
    if (!src) {
        dst[0] = '\0';
        return;
    }

    while (i + 1 < dst_size && src[i]) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static void u32_to_dec(uint32_t value, char* out, size_t out_size) {
    char rev[16];
    size_t n = 0;
    size_t pos = 0;

    if (out_size == 0) {
        return;
    }

    do {
        rev[n++] = (char)('0' + (value % 10u));
        value /= 10u;
    } while (value && n < sizeof(rev));

    while (n > 0 && pos + 1 < out_size) {
        out[pos++] = rev[--n];
    }
    out[pos] = '\0';
}

static void mem_zero(void* ptr, uint64_t size) {
    uint8_t* p = (uint8_t*)ptr;
    for (uint64_t i = 0; i < size; i++) {
        p[i] = 0u;
    }
}

static void mem_copy(void* dst, const void* src, uint64_t size) {
    uint8_t* d = (uint8_t*)dst;
    const uint8_t* s = (const uint8_t*)src;
    for (uint64_t i = 0; i < size; i++) {
        d[i] = s[i];
    }
}

static uint64_t align_up(uint64_t v, uint64_t a) {
    return (v + a - 1ULL) & ~(a - 1ULL);
}

static uint64_t align_down(uint64_t v, uint64_t a) {
    return v & ~(a - 1ULL);
}

static int blockio_evict_cache_entry(blockio_page_cache_entry_t* entry);

static void build_disk_name(uint32_t disk_id, char* out, size_t out_size) {
    char number[16];
    size_t pos = 0;

    str_copy(out, "disk", out_size);
    while (pos < out_size && out[pos]) {
        pos++;
    }

    u32_to_dec(disk_id, number, sizeof(number));
    for (size_t i = 0; number[i] && pos + 1 < out_size; i++) {
        out[pos++] = number[i];
    }
    out[pos] = '\0';
}

static blockio_page_cache_entry_t* blockio_cache_lookup(uint32_t disk_id, uint64_t page_index, uint8_t create) {
    blockio_page_cache_entry_t* free_slot = NULL;

    for (uint32_t i = 0; i < BLOCKIO_PAGE_CACHE_SLOTS; i++) {
        blockio_page_cache_entry_t* entry = &g_blockio_page_cache[i];
        if (!entry->used) {
            if (!free_slot) {
                free_slot = entry;
            }
            continue;
        }
        if (entry->disk_id == disk_id && entry->page_index == page_index) {
            return entry;
        }
    }

    if (create && !free_slot) {
        for (uint32_t i = 0; i < BLOCKIO_PAGE_CACHE_SLOTS; i++) {
            if (blockio_evict_cache_entry(&g_blockio_page_cache[i]) == 0) {
                free_slot = &g_blockio_page_cache[i];
                break;
            }
        }
    }

    if (!create || !free_slot) {
        return NULL;
    }

    free_slot->used = 1u;
    free_slot->dirty = 0u;
    free_slot->writable = 0u;
    free_slot->reserved0 = 0u;
    free_slot->reserved1 = 0u;
    free_slot->disk_id = disk_id;
    free_slot->reserved2 = 0u;
    free_slot->page_index = page_index;
    free_slot->phys = 0u;
    return free_slot;
}

static int blockio_window_reserve(uint64_t size_bytes, uint64_t* out_base) {
    uint64_t slots_needed;
    uint64_t base;

    if (!out_base || size_bytes == 0u) {
        return -1;
    }

    slots_needed = align_up(size_bytes, BLOCKIO_WINDOW_SLOT_SIZE) / BLOCKIO_WINDOW_SLOT_SIZE;
    if (slots_needed == 0u) {
        return -1;
    }
    if (g_blockio_window_next_slot + slots_needed > BLOCKIO_WINDOW_MAX_SLOTS) {
        return -1;
    }

    base = BLOCKIO_WINDOW_BASE + (uint64_t)g_blockio_window_next_slot * BLOCKIO_WINDOW_SLOT_SIZE;
    if (paging_kernel_reserve_window(base, slots_needed * BLOCKIO_WINDOW_SLOT_SIZE) != 0) {
        return -1;
    }

    g_blockio_window_next_slot += (uint32_t)slots_needed;
    *out_base = base;
    return 0;
}

static int blockio_evict_cache_entry(blockio_page_cache_entry_t* entry) {
    const blockio_disk_t* disk;
    uint64_t page_addr;

    if (!entry || !entry->used) {
        return -1;
    }
    disk = blockio_get_disk(entry->disk_id);
    if (!disk || !disk->backend_ops || disk->image_base == NULL || disk->image_size == 0u) {
        return -1;
    }
    if (entry->phys != 0u) {
        if (entry->dirty) {
            const uint8_t* page = (const uint8_t*)paging_phys_to_ptr(entry->phys);
            if (!page || !disk->backend_ops->write_page ||
                disk->backend_ops->write_page(disk->backend_ctx, entry->page_index, page) != 0) {
                return -1;
            }
        }
        page_addr = (uint64_t)(uintptr_t)disk->image_base + entry->page_index * BLOCKIO_PAGE_SIZE;
        if (paging_kernel_unmap_page(page_addr) != 0) {
            return -1;
        }
        pmm_free_page(entry->phys);
    }

    entry->used = 0u;
    entry->dirty = 0u;
    entry->writable = 0u;
    entry->reserved0 = 0u;
    entry->reserved1 = 0u;
    entry->disk_id = 0u;
    entry->reserved2 = 0u;
    entry->page_index = 0u;
    entry->phys = 0u;
    return 0;
}

static int blockio_sync_device(device_t* dev) {
    blockio_device_ctx_t* ctx = (blockio_device_ctx_t*)dev->ctx;
    if (!ctx || !ctx->disk) {
        return -1;
    }
    if (blockio_writeback_available(ctx->disk) == 0) {
        return 0;
    }
    return blockio_writeback_disk(ctx->disk);
}

static const device_ops_t g_blockio_ops = {
    .api_version = DEVICE_OPS_API_VERSION,
    .sync = blockio_sync_device,
};

static int blockio_register_disk_record(
    blockio_disk_t* disk,
    const char* driver_name,
    boot_info_t* boot,
    uint8_t* image_base,
    uint64_t image_size,
    uint64_t efi_block_io,
    uint64_t lba_start,
    uint64_t block_count,
    uint32_t media_id,
    uint32_t block_size,
    uint32_t read_only,
    uint32_t is_boot,
    uint32_t backend_kind,
    const blockio_backend_ops_t* backend_ops,
    void* backend_ctx
) {
    uint32_t disk_id = g_blockio_disk_count;

    if (!disk || !driver_name || disk_id >= BLOCKIO_MAX_DISKS) {
        return -1;
    }

    disk->boot = boot;
    disk->disk_id = disk_id;
    disk->image_base = image_base;
    disk->image_size = image_size;
    disk->efi_block_io = efi_block_io;
    disk->lba_start = lba_start;
    disk->block_count = block_count;
    disk->media_id = media_id;
    disk->block_size = block_size;
    disk->read_only = read_only;
    disk->is_boot = is_boot;
    disk->backend_kind = backend_kind;
    disk->backend_ops = backend_ops;
    disk->backend_ctx = backend_ctx;
    build_disk_name(disk_id, disk->name, sizeof(disk->name));

    g_blockio_ctx[disk_id].disk = disk;
    if (device_register(MYAOS_DEV_BLOCK, disk->name, driver_name, &g_blockio_ctx[disk_id], &g_blockio_ops, NULL) != 0) {
        return -1;
    }

    g_blockio_disk_count++;
    return 0;
}

static int blockio_add_firmware_disk(boot_info_t* boot, uint32_t index) {
    blockio_disk_t* disk;
    uint8_t* image_base;

    if (!boot || index >= BOOT_MAX_DISKS || g_blockio_disk_count >= BLOCKIO_MAX_DISKS) {
        return -1;
    }

    image_base = paging_phys_to_ptr(boot->disks[index].image_base);
    if (!image_base) {
        return -1;
    }
    disk = &g_blockio_disks[g_blockio_disk_count];
    return blockio_register_disk_record(
        disk,
        "efi-blockio",
        boot,
        image_base,
        boot->disks[index].image_size,
        boot->disks[index].efi_block_io,
        boot->disks[index].lba_start,
        boot->disks[index].block_count,
        boot->disks[index].media_id,
        boot->disks[index].block_size,
        boot->disks[index].read_only,
        boot->disks[index].is_boot,
        BLOCKIO_BACKEND_EFI,
        NULL,
        NULL
    );
}

static int blockio_add_boot_disk(boot_info_t* boot) {
    blockio_disk_t* disk;
    uint8_t* image_base;

    if (!boot || boot->boot_disk_base == 0 || boot->boot_disk_size == 0 || g_blockio_disk_count >= BLOCKIO_MAX_DISKS) {
        return -1;
    }

    image_base = paging_phys_to_ptr(boot->boot_disk_base);
    if (!image_base) {
        return -1;
    }
    disk = &g_blockio_disks[g_blockio_disk_count];
    return blockio_register_disk_record(
        disk,
        "efi-blockio",
        boot,
        image_base,
        boot->boot_disk_size,
        boot->efi_block_io,
        boot->boot_disk_lba_start,
        boot->boot_disk_block_count,
        boot->boot_disk_media_id,
        boot->boot_disk_block_size,
        boot->boot_disk_read_only,
        1u,
        BLOCKIO_BACKEND_EFI,
        NULL,
        NULL
    );
}

static int blockio_load_page_from_backend(const blockio_disk_t* disk, uint64_t page_index, uint8_t* page) {
    if (!disk || !page || !disk->backend_ops || !disk->backend_ops->read_page) {
        return -1;
    }
    if (disk->backend_ops->read_page(disk->backend_ctx, page_index, page) != 0) {
        return -1;
    }
    return 0;
}

static int blockio_flush_backend_page(const blockio_disk_t* disk, uint64_t page_index, const uint8_t* page) {
    if (!disk || !page || !disk->backend_ops || !disk->backend_ops->write_page) {
        return -1;
    }
    if (disk->backend_ops->write_page(disk->backend_ctx, page_index, page) != 0) {
        return -1;
    }
    return 0;
}

static int blockio_backend_write_bytes(const blockio_disk_t* disk, uint64_t offset, const uint8_t* data, uint32_t size) {
    uint32_t done = 0u;

    if (!disk || !disk->backend_ops || !data) {
        return -1;
    }

    while (done < size) {
        uint64_t abs = offset + (uint64_t)done;
        uint64_t page_index = abs / BLOCKIO_PAGE_SIZE;
        uint32_t in_page = (uint32_t)(abs % BLOCKIO_PAGE_SIZE);
        uint32_t part = size - done;
        blockio_page_cache_entry_t* entry;
        uint8_t* page = g_blockio_io_page;
        uint8_t cached = 0u;

        if (part > (uint32_t)BLOCKIO_PAGE_SIZE - in_page) {
            part = (uint32_t)BLOCKIO_PAGE_SIZE - in_page;
        }

        entry = blockio_cache_lookup(disk->disk_id, page_index, 0u);
        if (entry && entry->phys != 0u) {
            page = (uint8_t*)paging_phys_to_ptr(entry->phys);
            if (!page) {
                return -1;
            }
            cached = 1u;
        } else if (blockio_load_page_from_backend(disk, page_index, page) != 0) {
            return -1;
        }

        mem_copy(page + in_page, data + done, part);
        if (blockio_flush_backend_page(disk, page_index, page) != 0) {
            return -1;
        }
        if (cached) {
            entry->dirty = 0u;
            entry->writable = 0u;
            (void)paging_kernel_set_page_writable(
                (uint64_t)(uintptr_t)disk->image_base + page_index * BLOCKIO_PAGE_SIZE,
                0u
            );
        }
        done += part;
    }

    return 0;
}

static int blockio_flush_cache_for_disk(const blockio_disk_t* disk) {
    if (!disk || !disk->backend_ops) {
        return -1;
    }

    for (uint32_t i = 0; i < BLOCKIO_PAGE_CACHE_SLOTS; i++) {
        blockio_page_cache_entry_t* entry = &g_blockio_page_cache[i];
        if (!entry->used || entry->disk_id != disk->disk_id || entry->phys == 0u || !entry->dirty) {
            continue;
        }
        if (blockio_flush_backend_page(disk, entry->page_index, (const uint8_t*)paging_phys_to_ptr(entry->phys)) != 0) {
            return -1;
        }
        entry->dirty = 0u;
        entry->writable = 0u;
        (void)paging_kernel_set_page_writable(
            (uint64_t)(uintptr_t)disk->image_base + entry->page_index * BLOCKIO_PAGE_SIZE,
            0u
        );
    }

    if (disk->backend_ops->flush) {
        if (disk->backend_ops->flush(disk->backend_ctx) != 0) {
            return -1;
        }
    }
    return 0;
}

static int blockio_map_cache_page(const blockio_disk_t* disk, blockio_page_cache_entry_t* entry, uint64_t page_addr, uint8_t writable) {
    uint8_t map_writable;

    if (!disk || !entry || entry->phys == 0u) {
        return -1;
    }

    map_writable = (writable || entry->writable) ? 1u : 0u;
    if (paging_kernel_map_page(page_addr, entry->phys, map_writable) != 0) {
        return -1;
    }
    entry->writable = map_writable;
    if (map_writable) {
        entry->dirty = 1u;
    }
    return 0;
}

static int blockio_handle_cached_page_fault(const blockio_disk_t* disk, blockio_page_cache_entry_t* entry, uint64_t page_addr, uint64_t error_code) {
    uint64_t phys = 0u;
    uint8_t present = 0u;
    uint8_t writable = 0u;
    uint8_t write_fault = (error_code & 0x2u) ? 1u : 0u;

    if (paging_kernel_page_info(page_addr, &phys, &present, &writable) == 1 && present) {
        if (write_fault && !writable) {
            if (disk->read_only) {
                return -1;
            }
            if (paging_kernel_set_page_writable(page_addr, 1u) != 0) {
                return -1;
            }
            entry->dirty = 1u;
            entry->writable = 1u;
        }
        return 0;
    }

    if (blockio_map_cache_page(disk, entry, page_addr, write_fault) != 0) {
        return -1;
    }
    return 0;
}

int blockio_init(boot_info_t* boot) {
    int nvme_rc;
    int ahci_rc;

    g_blockio_disk_count = 0;
    g_blockio_window_next_slot = 0;
    for (uint32_t i = 0; i < BLOCKIO_PAGE_CACHE_SLOTS; i++) {
        g_blockio_page_cache[i].used = 0u;
        g_blockio_page_cache[i].dirty = 0u;
        g_blockio_page_cache[i].writable = 0u;
        g_blockio_page_cache[i].reserved0 = 0u;
        g_blockio_page_cache[i].reserved1 = 0u;
        g_blockio_page_cache[i].disk_id = 0u;
        g_blockio_page_cache[i].reserved2 = 0u;
        g_blockio_page_cache[i].page_index = 0u;
        g_blockio_page_cache[i].phys = 0u;
    }

    if (!boot) {
        return -1;
    }

    for (uint32_t i = 0; i < boot->disk_count && g_blockio_disk_count < BLOCKIO_MAX_DISKS; i++) {
        (void)blockio_add_firmware_disk(boot, i);
    }

    if (g_blockio_disk_count == 0u && blockio_add_boot_disk(boot) == 0) {
        /* Keep the boot-disk fallback only when firmware disks are absent. */
    }
    blockio_dbg_state("fw", 0);

    nvme_rc = nvme_init();
    blockio_dbg_state("nvme", nvme_rc);
    ahci_rc = ahci_init();
    blockio_dbg_state("ahci", ahci_rc);
    (void)nvme_rc;
    (void)ahci_rc;

    return g_blockio_disk_count > 0 ? 0 : -1;
}

uint32_t blockio_disk_count(void) {
    return g_blockio_disk_count;
}

const blockio_disk_t* blockio_get_disk(uint32_t disk_id) {
    if (disk_id >= g_blockio_disk_count) {
        return NULL;
    }
    return &g_blockio_disks[disk_id];
}

int blockio_disk_info(uint32_t disk_id, myaos_disk_info_t* out) {
    const blockio_disk_t* disk = blockio_get_disk(disk_id);

    if (!disk || !out) {
        return -1;
    }

    out->id = disk->disk_id;
    out->block_size = disk->block_size;
    out->block_count = disk->block_count;
    out->size_bytes = disk->image_size;
    out->read_only = (uint8_t)disk->read_only;
    out->is_boot = (uint8_t)disk->is_boot;
    str_copy(out->name, disk->name, sizeof(out->name));
    out->fs_name[0] = '\0';
    return 0;
}

int blockio_list_disks(myaos_disk_info_t* out, uint32_t max_entries, uint32_t* out_count) {
    uint32_t count = g_blockio_disk_count;

    if (!out_count) {
        return -1;
    }
    if (count > max_entries) {
        count = max_entries;
    }

    for (uint32_t i = 0; i < count; i++) {
        (void)blockio_disk_info(i, &out[i]);
    }
    *out_count = count;
    return 0;
}

static int blockio_disk_range_ok(const blockio_disk_t* disk, uint64_t offset, uint32_t size) {
    if (!disk || !disk->image_base) {
        return -1;
    }
    if (offset > disk->image_size) {
        return -1;
    }
    if ((uint64_t)size > disk->image_size - offset) {
        return -1;
    }
    return 0;
}

int blockio_read_bytes(uint32_t disk_id, uint64_t offset, void* out_buf, uint32_t size, uint32_t* out_read) {
    const blockio_disk_t* disk = blockio_get_disk(disk_id);

    if (out_read) {
        *out_read = 0u;
    }
    if (!out_buf && size != 0u) {
        return -1;
    }
    if (blockio_disk_range_ok(disk, offset, size) != 0) {
        return -1;
    }
    if (size != 0u) {
        mem_copy(out_buf, disk->image_base + offset, size);
    }
    if (out_read) {
        *out_read = size;
    }
    return 0;
}

int blockio_write_bytes(uint32_t disk_id, uint64_t offset, const void* data, uint32_t size, uint32_t* out_written) {
    const blockio_disk_t* disk = blockio_get_disk(disk_id);

    if (out_written) {
        *out_written = 0u;
    }
    if (!data && size != 0u) {
        return -1;
    }
    if (blockio_disk_range_ok(disk, offset, size) != 0) {
        return -1;
    }
    if (disk->read_only) {
        return -2;
    }
    if (disk->backend_kind != BLOCKIO_BACKEND_MEMORY && blockio_writeback_available(disk) == 0) {
        return -3;
    }
    if (size != 0u) {
        if (disk->backend_ops) {
            if (blockio_backend_write_bytes(disk, offset, (const uint8_t*)data, size) != 0) {
                return -3;
            }
        } else {
            mem_copy(disk->image_base + offset, data, size);
        }
    }
    if (out_written) {
        *out_written = size;
    }
    return 0;
}

int blockio_sync_disk_id(uint32_t disk_id) {
    const blockio_disk_t* disk = blockio_get_disk(disk_id);

    if (!disk) {
        return -1;
    }
    if (disk->backend_kind == BLOCKIO_BACKEND_MEMORY) {
        return 0;
    }
    return blockio_writeback_disk(disk);
}

int blockio_register_window_disk(
    const char* driver_name,
    const blockio_backend_ops_t* backend_ops,
    void* backend_ctx,
    uint64_t image_size,
    uint32_t block_size,
    uint64_t lba_start,
    uint64_t block_count,
    uint32_t media_id,
    uint32_t read_only,
    uint32_t* out_disk_id
) {
    blockio_disk_t* disk;
    uint64_t window_base;

    if (!driver_name || !backend_ops || !backend_ops->read_page || !backend_ops->write_page || !out_disk_id) {
        return -1;
    }
    if (g_blockio_disk_count >= BLOCKIO_MAX_DISKS || image_size == 0u) {
        return -1;
    }
    if (block_size == 0u) {
        block_size = BLOCKIO_DEFAULT_BLOCK_SIZE;
    }
    if ((image_size % block_size) != 0u || block_count == 0u) {
        return -1;
    }
    if (blockio_window_reserve(image_size, &window_base) != 0) {
        return -1;
    }

    disk = &g_blockio_disks[g_blockio_disk_count];
    if (blockio_register_disk_record(
        disk,
        driver_name,
        NULL,
            (uint8_t*)window_base,
            image_size,
            0u,
            lba_start,
            block_count,
            media_id,
            block_size,
            read_only,
            0u,
            BLOCKIO_BACKEND_WINDOW,
            backend_ops,
            backend_ctx
        ) != 0) {
        return -1;
    }

    *out_disk_id = disk->disk_id;
    return 0;
}

int blockio_hotplug_ramdisk(uint64_t size_bytes, uint32_t block_size, uint32_t* out_disk_id) {
    blockio_disk_t* disk;
    uint32_t disk_id;

    if (!out_disk_id || size_bytes == 0u) {
        return -1;
    }
    if (g_blockio_disk_count >= BLOCKIO_MAX_DISKS) {
        return -1;
    }
    if (block_size == 0u) {
        block_size = BLOCKIO_DEFAULT_BLOCK_SIZE;
    }
    if ((size_bytes % block_size) != 0u || size_bytes < block_size) {
        return -1;
    }
    if (size_bytes > BLOCKIO_HOTPLUG_MAX_BYTES) {
        return -1;
    }

    disk_id = g_blockio_disk_count;
    disk = &g_blockio_disks[disk_id];
    disk->boot = NULL;
    disk->disk_id = disk_id;
    disk->image_base = (uint8_t*)kmalloc((size_t)size_bytes);
    if (!disk->image_base) {
        return -1;
    }
    mem_zero(disk->image_base, size_bytes);

    disk->image_size = size_bytes;
    disk->efi_block_io = 0u;
    disk->lba_start = 0u;
    disk->block_count = size_bytes / block_size;
    disk->media_id = 0u;
    disk->block_size = block_size;
    disk->read_only = 0u;
    disk->is_boot = 0u;
    disk->backend_kind = BLOCKIO_BACKEND_MEMORY;
    disk->backend_ops = NULL;
    disk->backend_ctx = NULL;
    build_disk_name(disk_id, disk->name, sizeof(disk->name));

    g_blockio_ctx[disk_id].disk = disk;
    if (device_register(MYAOS_DEV_BLOCK, disk->name, "ramdisk-hotplug", &g_blockio_ctx[disk_id], &g_blockio_ops, NULL) != 0) {
        kfree(disk->image_base);
        disk->image_base = NULL;
        return -1;
    }

    g_blockio_disk_count++;
    *out_disk_id = disk_id;
    return 0;
}

int blockio_writeback_disk(const blockio_disk_t* disk) {
    if (!disk) {
        return -1;
    }

    if (disk->backend_ops) {
        return blockio_flush_cache_for_disk(disk);
    }

    if (!disk->boot) {
        return -1;
    }
    if (blockio_writeback_available(disk) == 0) {
        return -2;
    }
    if (disk->efi_block_io == 0 || !disk->image_base) {
        return -3;
    }
    if (disk->block_size == 0 || disk->block_count == 0) {
        return -3;
    }

    {
        efi_block_io_protocol_t* block_io = (efi_block_io_protocol_t*)(uintptr_t)disk->efi_block_io;
        uint8_t* ptr = disk->image_base;
        uint64_t lba = disk->lba_start;
        uint64_t remaining_blocks = disk->block_count;
        uint64_t block_size = disk->block_size;
        const uint64_t chunk_blocks = 128;

        if (!block_io->write_blocks) {
            return -3;
        }

        while (remaining_blocks > 0) {
            uint64_t blocks_now = (remaining_blocks < chunk_blocks) ? remaining_blocks : chunk_blocks;
            uint64_t bytes_now = blocks_now * block_size;

            efi_status_t status = block_io->write_blocks(
                block_io,
                disk->media_id,
                lba,
                bytes_now,
                (void*)ptr
            );
            if (status != 0) {
                return -4;
            }

            ptr += bytes_now;
            lba += blocks_now;
            remaining_blocks -= blocks_now;
        }

        if (block_io->flush_blocks) {
            efi_status_t flush_status = block_io->flush_blocks(block_io);
            if (flush_status != 0) {
                return -5;
            }
        }
    }

    return 0;
}

int blockio_writeback_available(const blockio_disk_t* disk) {
    if (!disk) {
        return 0;
    }
    if (disk->read_only) {
        return 0;
    }
    if (disk->backend_ops) {
        return 1;
    }
    if (!disk->boot) {
        return 0;
    }
    if (disk->boot->boot_services_active == 0u) {
        return 0;
    }
    if (disk->efi_block_io == 0u || !disk->image_base) {
        return 0;
    }
    if (disk->block_size == 0u || disk->block_count == 0u) {
        return 0;
    }
    return 1;
}

int blockio_handle_page_fault(uint64_t fault_addr, uint64_t error_code) {
    const blockio_disk_t* disk = NULL;
    blockio_page_cache_entry_t* entry = NULL;
    uint64_t page_addr;
    uint64_t offset;
    uint64_t page_index;
    uint8_t write_fault = (error_code & 0x2u) ? 1u : 0u;
    uint8_t user_fault = (error_code & 0x4u) ? 1u : 0u;

    if (user_fault) {
        return -1;
    }

    page_addr = align_down(fault_addr, BLOCKIO_PAGE_SIZE);
    for (uint32_t i = 0; i < g_blockio_disk_count; i++) {
        const blockio_disk_t* candidate = &g_blockio_disks[i];

        if (!candidate->backend_ops || candidate->image_base == NULL || candidate->image_size == 0u) {
            continue;
        }
        if (fault_addr < (uint64_t)(uintptr_t)candidate->image_base) {
            continue;
        }

        offset = fault_addr - (uint64_t)(uintptr_t)candidate->image_base;
        if (offset >= candidate->image_size) {
            continue;
        }

        disk = candidate;
        page_index = offset / BLOCKIO_PAGE_SIZE;
        break;
    }

    if (!disk) {
        return -1;
    }

    if (write_fault && disk->read_only) {
        return -1;
    }

    entry = blockio_cache_lookup(disk->disk_id, page_index, 1u);
    if (!entry) {
        return -1;
    }

    if (entry->phys != 0u) {
        return blockio_handle_cached_page_fault(disk, entry, page_addr, error_code);
    }

    entry->phys = pmm_alloc_page();
    if (entry->phys == 0u) {
        entry->used = 0u;
        return -1;
    }

    {
        uint8_t* page = (uint8_t*)paging_phys_to_ptr(entry->phys);
        if (!page) {
            pmm_free_page(entry->phys);
            entry->used = 0u;
            entry->phys = 0u;
            return -1;
        }

        mem_zero(page, BLOCKIO_PAGE_SIZE);
        if (blockio_load_page_from_backend(disk, page_index, page) != 0) {
            pmm_free_page(entry->phys);
            entry->used = 0u;
            entry->phys = 0u;
            return -1;
        }
    }

    entry->dirty = write_fault ? 1u : 0u;
    entry->writable = write_fault ? 1u : 0u;
    if (paging_kernel_map_page(page_addr, entry->phys, write_fault) != 0) {
        pmm_free_page(entry->phys);
        entry->used = 0u;
        entry->phys = 0u;
        entry->dirty = 0u;
        entry->writable = 0u;
        return -1;
    }
    return 0;
}

int blockio_writeback(boot_info_t* boot) {
    int first_error = 0;
    uint8_t any_success = 0u;

    if (!boot) {
        return -1;
    }

    for (uint32_t i = 0; i < g_blockio_disk_count; i++) {
        const blockio_disk_t* disk = &g_blockio_disks[i];
        int rc;

        if (disk->boot != boot || disk->read_only) {
            continue;
        }

        rc = blockio_writeback_disk(disk);
        if (rc == 0) {
            any_success = 1u;
        } else if (first_error == 0) {
            first_error = rc;
        }
    }

    return any_success ? 0 : first_error;
}
