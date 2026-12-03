#ifndef VFS_MYAFS_H
#define VFS_MYAFS_H

#include "vfs.h"
#include "blockio.h"
#include <myafs/ondisk.h>

#define MYAFS_MAX_NODES MYAFS_V2_NODE_CAPACITY
#define MYAFS_FILE_DATA_MAX MYAFS_V2_NODE_DATA_MAX

#define MYAFS_BACKING_MEM 0u
#define MYAFS_BACKING_LEGACY 1u
#define MYAFS_BACKING_V2 2u

typedef struct {
    uint8_t used;
    uint8_t is_dir;
    uint8_t extent_backed;
    uint8_t reserved0;
    char path[MYAFS_V2_NODE_PATH_MAX];
    uint32_t size;
    uint32_t capacity;
    uint8_t* data;
} myafs_node_t;

typedef struct {
    uint8_t used;
    uint8_t reserved0[3];
    uint32_t node_index;
    uint32_t chunk_index;
    uint64_t file_offset;
    uint64_t data_offset;
    uint32_t data_size;
    uint32_t reserved1;
} myafs_runtime_extent_t;

typedef struct {
    char label[MYAOS_NAME_MAX];
    myafs_node_t nodes[MYAFS_MAX_NODES];
    myafs_runtime_extent_t extents[MYAFS_V2_EXTENT_CAPACITY];
    const blockio_disk_t* disk;
    uint64_t payload_offset;
    uint64_t payload_bytes;
    uint64_t extent_table_offset;
    uint64_t extent_data_offset;
    uint64_t extent_data_next;
    uint32_t extent_count;
    uint32_t extent_chunk_size;
    uint8_t backing;
    uint8_t dirty;
    uint8_t v2_native;
    uint8_t reserved0[3];
} vfs_myafs_t;

void vfs_myafs_init(vfs_myafs_t* mount, const char* label);
int vfs_myafs_probe_disk(const blockio_disk_t* disk);
int vfs_myafs_disk_label(const blockio_disk_t* disk, char* out, size_t out_size);
int vfs_myafs_mount_disk(vfs_myafs_t* mount, const blockio_disk_t* disk);
const vfs_ops_t* vfs_myafs_ops(void);

#endif
