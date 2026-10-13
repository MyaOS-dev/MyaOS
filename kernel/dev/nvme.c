#include "nvme.h"

#include "atomic.h"
#include "blockio.h"
#include "device.h"
#include "pci.h"
#include "paging.h"
#include "pmm.h"
#include <stddef.h>
#include <stdint.h>

#define NVME_PCI_CLASS_STORAGE 0x01u
#define NVME_PCI_SUBCLASS_NVM 0x08u
#define NVME_PCI_PROGIF_NVM 0x02u

#define NVME_REG_CAP 0x0000u
#define NVME_REG_VS 0x0008u
#define NVME_REG_INTMS 0x000Cu
#define NVME_REG_INTMC 0x0010u
#define NVME_REG_CC 0x0014u
#define NVME_REG_CSTS 0x001Cu
#define NVME_REG_AQA 0x0024u
#define NVME_REG_ASQ 0x0028u
#define NVME_REG_ACQ 0x0030u
#define NVME_REG_DOORBELL_BASE 0x1000u

#define NVME_CC_EN 0x00000001u
#define NVME_CC_CSS_NVM 0x00000000u
#define NVME_CC_MPS_SHIFT 7u
#define NVME_CC_MPS_MASK (0xFu << NVME_CC_MPS_SHIFT)
#define NVME_CC_AMS_SHIFT 11u
#define NVME_CC_AMS_MASK (0x7u << NVME_CC_AMS_SHIFT)
#define NVME_CC_SHN_SHIFT 14u
#define NVME_CC_SHN_MASK (0x3u << NVME_CC_SHN_SHIFT)
#define NVME_CC_IOSQES_SHIFT 16u
#define NVME_CC_IOCQES_SHIFT 20u

#define NVME_AQA_ASQS_SHIFT 0u
#define NVME_AQA_ACQS_SHIFT 16u

#define NVME_ADMIN_QUEUE_DEPTH 64u
#define NVME_IO_QUEUE_DEPTH 64u
#define NVME_MAX_CONTROLLERS 4u
#define NVME_MAX_NAMESPACES 16u
#define NVME_PAGE_SIZE 4096u
#define NVME_IDENTIFY_DATA_SIZE 4096u
#define NVME_IDENTIFY_NAMESPACE_LIST_ENTRIES (NVME_IDENTIFY_DATA_SIZE / sizeof(uint32_t))
#define NVME_COMMAND_TIMEOUT_SPINS 1000000u

#define NVME_ADMIN_OPC_DELETE_SQ 0x00u
#define NVME_ADMIN_OPC_CREATE_SQ 0x01u
#define NVME_ADMIN_OPC_DELETE_CQ 0x04u
#define NVME_ADMIN_OPC_CREATE_CQ 0x05u
#define NVME_ADMIN_OPC_IDENTIFY 0x06u
#define NVME_ADMIN_OPC_SET_FEATURES 0x09u

#define NVME_ADMIN_CNS_NS 0x00u
#define NVME_ADMIN_CNS_CTRL 0x01u
#define NVME_ADMIN_CNS_NS_ACTIVE_LIST 0x02u

#define NVME_FEATURE_NUMBER_OF_QUEUES 0x07u

#define NVME_NVM_OPC_FLUSH 0x00u
#define NVME_NVM_OPC_WRITE 0x01u
#define NVME_NVM_OPC_READ 0x02u

#define NVME_NS_ATTR_RO 0x01u
#define NVME_NS_FLBAS_LBA_MASK 0x0Fu

typedef struct __attribute__((packed)) {
    uint32_t cdw0;
    uint32_t rsvd1;
    uint16_t sq_head;
    uint16_t sq_id;
    uint16_t cid;
    uint16_t status;
} nvme_completion_t;

typedef struct __attribute__((packed)) {
    uint8_t opc;
    uint8_t fuse_psdt;
    uint16_t cid;
    uint32_t nsid;
    uint64_t rsvd2;
    uint64_t mptr;
    uint64_t prp1;
    uint64_t prp2;
    uint32_t cdw10;
    uint32_t cdw11;
    uint32_t cdw12;
    uint32_t cdw13;
    uint32_t cdw14;
    uint32_t cdw15;
} nvme_command_t;

typedef struct __attribute__((packed)) {
    uint16_t ms;
    uint8_t ds;
    uint8_t rp;
} nvme_lbaf_t;

typedef struct __attribute__((packed)) {
    uint64_t nsze;
    uint64_t ncap;
    uint64_t nuse;
    uint8_t nsfeat;
    uint8_t nlbaf;
    uint8_t flbas;
    uint8_t mc;
    uint8_t dpc;
    uint8_t dps;
    uint8_t nmic;
    uint8_t rescap;
    uint8_t fpi;
    uint8_t dlfeat;
    uint16_t nawun;
    uint16_t nawupf;
    uint16_t nacwu;
    uint16_t nabsn;
    uint16_t nabo;
    uint16_t nabspf;
    uint16_t noiob;
    uint8_t nvmcap[16];
    uint16_t npwg;
    uint16_t npwa;
    uint16_t npdg;
    uint16_t npda;
    uint16_t nows;
    uint8_t rsvd74[18];
    uint32_t anagrpid;
    uint8_t rsvd96[3];
    uint8_t nsattr;
    uint16_t nvmsetid;
    uint16_t endgid;
    uint8_t nguid[16];
    uint8_t eui64[8];
    nvme_lbaf_t lbaf[64];
    uint8_t vs[3712];
} nvme_id_ns_t;

typedef struct {
    uint8_t in_use;
    uint8_t reserved0;
    uint16_t reserved1;
    uint32_t ctrl_index;
    uint32_t nsid;
    uint32_t block_size;
    uint32_t read_only;
    uint64_t block_count;
    uint64_t size_bytes;
} nvme_namespace_ctx_t;

typedef struct {
    uint16_t qid;
    uint16_t depth;
    uint16_t sq_tail;
    uint16_t cq_head;
    uint8_t cq_phase;
    uint8_t reserved0;
    uint32_t reserved1;
    nvme_command_t* sq;
    nvme_completion_t* cq;
    uint64_t sq_phys;
    uint64_t cq_phys;
} nvme_queue_t;

typedef struct {
    uint8_t in_use;
    uint8_t present;
    uint8_t ready;
    uint8_t reserved0;
    uint8_t pci_bus;
    uint8_t pci_slot;
    uint8_t pci_func;
    uint8_t reserved1;
    uint16_t device_id;
    uint16_t reserved2;
    uint64_t cap;
    volatile uint8_t* mmio;
    uint32_t doorbell_stride;
    uint32_t page_shift;
    uint32_t max_queue_entries;
    uint32_t next_cid;
    volatile uint32_t lock;
    nvme_queue_t adminq;
    nvme_queue_t ioq;
    uint32_t namespace_count;
    nvme_namespace_ctx_t namespaces[NVME_MAX_NAMESPACES];
} nvme_ctrl_t;

static nvme_ctrl_t g_ctrls[NVME_MAX_CONTROLLERS];
static uint32_t g_ctrl_count;
static uint32_t g_ns_count;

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

static uint64_t align_down(uint64_t v, uint64_t a) {
    return v & ~(a - 1ULL);
}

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

static inline uint32_t mmio_read32(volatile uint8_t* base, uint32_t off) {
    volatile uint32_t* ptr = (volatile uint32_t*)(uintptr_t)(base + off);
    return *ptr;
}

static inline void mmio_write32(volatile uint8_t* base, uint32_t off, uint32_t value) {
    volatile uint32_t* ptr = (volatile uint32_t*)(uintptr_t)(base + off);
    *ptr = value;
}

static inline uint64_t mmio_read64(volatile uint8_t* base, uint32_t off) {
    uint64_t low = (uint64_t)mmio_read32(base, off);
    uint64_t high = (uint64_t)mmio_read32(base, (uint32_t)(off + 4u));
    return low | (high << 32);
}

static inline void mmio_write64(volatile uint8_t* base, uint32_t off, uint64_t value) {
    mmio_write32(base, off, (uint32_t)(value & 0xFFFFFFFFu));
    mmio_write32(base, (uint32_t)(off + 4u), (uint32_t)(value >> 32));
}

static int ctrl_lock_try_enter(nvme_ctrl_t* ctrl) {
    while (mya_atomic_test_and_set_u32(&ctrl->lock)) {
        cpu_relax();
    }
    return 0;
}

static void ctrl_lock_leave(nvme_ctrl_t* ctrl) {
    mya_atomic_clear_u32(&ctrl->lock);
}

static uint32_t nvme_doorbell_stride_bytes(const nvme_ctrl_t* ctrl) {
    return ctrl->doorbell_stride;
}

static uint32_t nvme_sq_db_offset(const nvme_ctrl_t* ctrl, uint16_t qid) {
    return (uint32_t)(NVME_REG_DOORBELL_BASE + ((uint32_t)qid * 2u * nvme_doorbell_stride_bytes(ctrl)));
}

static uint32_t nvme_cq_db_offset(const nvme_ctrl_t* ctrl, uint16_t qid) {
    return (uint32_t)(NVME_REG_DOORBELL_BASE + ((uint32_t)qid * 2u * nvme_doorbell_stride_bytes(ctrl)) + nvme_doorbell_stride_bytes(ctrl));
}

static uint32_t nvme_cap_mqes(uint64_t cap) {
    return (uint32_t)(cap & 0xFFFFu);
}

static uint32_t nvme_cap_strd(uint64_t cap) {
    return (uint32_t)((cap >> 32) & 0xFu);
}

static uint32_t nvme_cap_mpsmin(uint64_t cap) {
    return (uint32_t)((cap >> 48) & 0xFu);
}

static int nvme_wait_ready(nvme_ctrl_t* ctrl, uint8_t want_ready) {
    for (uint32_t i = 0; i < 1000000u; i++) {
        uint32_t csts = mmio_read32(ctrl->mmio, NVME_REG_CSTS);
        if (((csts & 0x1u) != 0u) == (want_ready != 0u)) {
            return 0;
        }
        if ((csts & 0x2u) != 0u) {
            return -1;
        }
        cpu_relax();
    }
    return -1;
}

static uint16_t nvme_next_cid(nvme_ctrl_t* ctrl) {
    uint16_t cid = (uint16_t)(ctrl->next_cid & 0xFFFFu);
    ctrl->next_cid = (ctrl->next_cid + 1u) & 0xFFFFu;
    if (cid == 0u) {
        cid = (uint16_t)(ctrl->next_cid & 0xFFFFu);
        ctrl->next_cid = (ctrl->next_cid + 1u) & 0xFFFFu;
    }
    return cid;
}

static void nvme_queue_reset(nvme_queue_t* q);
static int nvme_queue_init(nvme_queue_t* q, uint16_t qid, uint16_t depth) {
    q->qid = qid;
    q->depth = depth;
    q->sq_tail = 0u;
    q->cq_head = 0u;
    q->cq_phase = 1u;
    q->reserved0 = 0u;
    q->reserved1 = 0u;
    q->sq_phys = pmm_alloc_page();
    q->cq_phys = pmm_alloc_page();
    if (q->sq_phys == 0u || q->cq_phys == 0u) {
        if (q->sq_phys != 0u) {
            pmm_free_page(q->sq_phys);
        }
        if (q->cq_phys != 0u) {
            pmm_free_page(q->cq_phys);
        }
        q->sq_phys = 0u;
        q->cq_phys = 0u;
        return -1;
    }

    q->sq = (nvme_command_t*)paging_phys_to_ptr(q->sq_phys);
    q->cq = (nvme_completion_t*)paging_phys_to_ptr(q->cq_phys);
    if (!q->sq || !q->cq) {
        nvme_queue_reset(q);
        return -1;
    }
    mem_zero(q->sq, NVME_PAGE_SIZE);
    mem_zero(q->cq, NVME_PAGE_SIZE);
    return 0;
}

static void nvme_queue_reset(nvme_queue_t* q) {
    if (!q) {
        return;
    }
    if (q->sq_phys != 0u) {
        pmm_free_page(q->sq_phys);
    }
    if (q->cq_phys != 0u) {
        pmm_free_page(q->cq_phys);
    }
    q->sq_phys = 0u;
    q->cq_phys = 0u;
    q->sq = NULL;
    q->cq = NULL;
}

static int nvme_issue_and_wait(nvme_ctrl_t* ctrl, nvme_queue_t* q, nvme_command_t* cmd, nvme_completion_t* out_cqe) {
    uint16_t tail;
    uint16_t cid;
    nvme_command_t* sq;
    nvme_completion_t* cq;

    if (!ctrl || !q || !cmd || !q->sq || !q->cq) {
        return -1;
    }

    ctrl_lock_try_enter(ctrl);

    sq = q->sq;
    cq = q->cq;
    tail = q->sq_tail;
    cmd->cid = nvme_next_cid(ctrl);
    cid = cmd->cid;
    mem_copy(&sq[tail], cmd, sizeof(*cmd));
    mya_atomic_fence();

    mmio_write32(ctrl->mmio, nvme_sq_db_offset(ctrl, q->qid), (uint32_t)((tail + 1u) % q->depth));
    tail = (uint16_t)((tail + 1u) % q->depth);
    q->sq_tail = tail;

    for (uint32_t wait = 0u; wait < NVME_COMMAND_TIMEOUT_SPINS; wait++) {
        nvme_completion_t cqe = cq[q->cq_head];
        if ((cqe.status & 0x1u) != q->cq_phase) {
            cpu_relax();
            continue;
        }
        if (out_cqe) {
            *out_cqe = cqe;
        }
        if (cqe.cid != cid) {
            ctrl_lock_leave(ctrl);
            return -1;
        }
        if ((cqe.status >> 1) != 0u) {
            ctrl_lock_leave(ctrl);
            return -1;
        }
        q->cq_head = (uint16_t)((q->cq_head + 1u) % q->depth);
        if (q->cq_head == 0u) {
            q->cq_phase ^= 1u;
        }
        mmio_write32(ctrl->mmio, nvme_cq_db_offset(ctrl, q->qid), q->cq_head);
        ctrl_lock_leave(ctrl);
        return 0;
    }

    ctrl_lock_leave(ctrl);
    return -1;
}

static int nvme_admin_command(nvme_ctrl_t* ctrl, nvme_command_t* cmd, nvme_completion_t* out_cqe) {
    return nvme_issue_and_wait(ctrl, &ctrl->adminq, cmd, out_cqe);
}

static int nvme_set_number_of_queues(nvme_ctrl_t* ctrl, uint16_t requested_queues) {
    nvme_command_t cmd;
    nvme_completion_t cqe;

    mem_zero(&cmd, sizeof(cmd));
    cmd.opc = NVME_ADMIN_OPC_SET_FEATURES;
    cmd.nsid = 0u;
    cmd.cdw10 = NVME_FEATURE_NUMBER_OF_QUEUES;
    cmd.cdw11 = ((uint32_t)(requested_queues - 1u) << 16) | (uint32_t)(requested_queues - 1u);
    if (nvme_admin_command(ctrl, &cmd, &cqe) != 0) {
        return -1;
    }
    return 0;
}

static int nvme_create_io_completion_queue(nvme_ctrl_t* ctrl, uint16_t qid, uint16_t depth) {
    nvme_command_t cmd;
    nvme_completion_t cqe;

    mem_zero(&cmd, sizeof(cmd));
    cmd.opc = NVME_ADMIN_OPC_CREATE_CQ;
    cmd.prp1 = ctrl->ioq.cq_phys;
    cmd.cdw10 = ((uint32_t)(depth - 1u) << 16) | qid;
    cmd.cdw11 = 0x1u;
    if (nvme_admin_command(ctrl, &cmd, &cqe) != 0) {
        return -1;
    }
    return 0;
}

static int nvme_create_io_submission_queue(nvme_ctrl_t* ctrl, uint16_t qid, uint16_t depth, uint16_t cqid) {
    nvme_command_t cmd;
    nvme_completion_t cqe;

    mem_zero(&cmd, sizeof(cmd));
    cmd.opc = NVME_ADMIN_OPC_CREATE_SQ;
    cmd.prp1 = ctrl->ioq.sq_phys;
    cmd.cdw10 = ((uint32_t)(depth - 1u) << 16) | qid;
    cmd.cdw11 = 0x1u | ((uint32_t)cqid << 16);
    if (nvme_admin_command(ctrl, &cmd, &cqe) != 0) {
        return -1;
    }
    return 0;
}

static int nvme_identify_buffer(nvme_ctrl_t* ctrl, uint32_t cns, uint32_t nsid, void* out_buf, size_t out_size) {
    nvme_command_t cmd;
    nvme_completion_t cqe;

    if (!ctrl || !out_buf || out_size < NVME_IDENTIFY_DATA_SIZE) {
        return -1;
    }

    mem_zero(&cmd, sizeof(cmd));
    cmd.opc = NVME_ADMIN_OPC_IDENTIFY;
    cmd.nsid = nsid;
    cmd.prp1 = paging_ptr_to_phys(out_buf);
    cmd.cdw10 = cns;
    if (nvme_admin_command(ctrl, &cmd, &cqe) != 0) {
        return -1;
    }
    return 0;
}

static int nvme_identify_ns(nvme_ctrl_t* ctrl, uint32_t nsid, nvme_id_ns_t* out_ns) {
    return nvme_identify_buffer(ctrl, NVME_ADMIN_CNS_NS, nsid, out_ns, sizeof(*out_ns));
}

static int nvme_identify_ns_active_list(nvme_ctrl_t* ctrl, uint32_t* out_nsids, size_t max_entries, uint32_t* out_count) {
    uint32_t* list;
    uint64_t phys;
    uint32_t count = 0u;

    if (!ctrl || !out_nsids || !out_count || max_entries == 0u) {
        return -1;
    }

    phys = pmm_alloc_page();
    if (phys == 0u) {
        return -1;
    }
    list = (uint32_t*)paging_phys_to_ptr(phys);
    if (!list) {
        pmm_free_page(phys);
        return -1;
    }
    mem_zero(list, NVME_PAGE_SIZE);
    if (nvme_identify_buffer(ctrl, NVME_ADMIN_CNS_NS_ACTIVE_LIST, 0u, list, NVME_IDENTIFY_DATA_SIZE) != 0) {
        pmm_free_page(phys);
        return -1;
    }

    for (uint32_t i = 0u; i < NVME_IDENTIFY_NAMESPACE_LIST_ENTRIES && count < max_entries; i++) {
        if (list[i] == 0u) {
            continue;
        }
        out_nsids[count++] = list[i];
    }

    pmm_free_page(phys);
    *out_count = count;
    return 0;
}

static int nvme_read_page(void* ctx, uint64_t page_index, void* out_page);
static int nvme_write_page(void* ctx, uint64_t page_index, const void* in_page);
static int nvme_flush(void* ctx);

static const blockio_backend_ops_t g_nvme_backend_ops = {
    .read_page = nvme_read_page,
    .write_page = nvme_write_page,
    .flush = nvme_flush,
};

static int nvme_submit_io_transfer(nvme_namespace_ctx_t* ns, uint64_t page_index, void* buffer, uint8_t write) {
    nvme_ctrl_t* ctrl;
    nvme_command_t cmd;
    uint64_t offset_bytes;
    uint64_t remaining_bytes;
    uint64_t transfer_bytes;
    uint64_t lba;
    uint32_t sectors;

    if (!ns || !buffer || !ns->in_use) {
        return -1;
    }
    if (ns->block_size == 0u || ns->size_bytes == 0u) {
        return -1;
    }
    if (NVME_PAGE_SIZE % ns->block_size != 0u) {
        return -1;
    }

    ctrl = &g_ctrls[ns->ctrl_index];
    offset_bytes = page_index * (uint64_t)NVME_PAGE_SIZE;
    if (offset_bytes >= ns->size_bytes) {
        if (write) {
            return -1;
        }
        mem_zero(buffer, NVME_PAGE_SIZE);
        return 0;
    }

    remaining_bytes = ns->size_bytes - offset_bytes;
    transfer_bytes = remaining_bytes < NVME_PAGE_SIZE ? remaining_bytes : NVME_PAGE_SIZE;
    if (transfer_bytes == 0u) {
        if (!write) {
            mem_zero(buffer, NVME_PAGE_SIZE);
            return 0;
        }
        return -1;
    }
    if ((transfer_bytes % ns->block_size) != 0u) {
        return -1;
    }

    sectors = (uint32_t)(transfer_bytes / ns->block_size);
    if (sectors == 0u) {
        return write ? -1 : 0;
    }

    lba = offset_bytes / (uint64_t)ns->block_size;

    mem_zero(&cmd, sizeof(cmd));
    cmd.opc = write ? NVME_NVM_OPC_WRITE : NVME_NVM_OPC_READ;
    cmd.nsid = ns->nsid;
    cmd.prp1 = paging_ptr_to_phys(buffer);
    cmd.prp2 = 0u;
    cmd.cdw10 = (uint32_t)(lba & 0xFFFFFFFFu);
    cmd.cdw11 = (uint32_t)((lba >> 32) & 0xFFFFu);
    cmd.cdw12 = (sectors - 1u);

    return nvme_issue_and_wait(ctrl, &ctrl->ioq, &cmd, NULL);
}

static int nvme_read_page(void* ctx, uint64_t page_index, void* out_page) {
    nvme_namespace_ctx_t* ns = (nvme_namespace_ctx_t*)ctx;
    return nvme_submit_io_transfer(ns, page_index, out_page, 0u);
}

static int nvme_write_page(void* ctx, uint64_t page_index, const void* in_page) {
    nvme_namespace_ctx_t* ns = (nvme_namespace_ctx_t*)ctx;
    return nvme_submit_io_transfer(ns, page_index, (void*)in_page, 1u);
}

static int nvme_flush(void* ctx) {
    nvme_namespace_ctx_t* ns = (nvme_namespace_ctx_t*)ctx;
    nvme_ctrl_t* ctrl;
    nvme_command_t cmd;
    nvme_completion_t cqe;

    if (!ns || !ns->in_use) {
        return -1;
    }
    ctrl = &g_ctrls[ns->ctrl_index];
    mem_zero(&cmd, sizeof(cmd));
    cmd.opc = NVME_NVM_OPC_FLUSH;
    cmd.nsid = ns->nsid;
    if (nvme_issue_and_wait(ctrl, &ctrl->ioq, &cmd, &cqe) == 0) {
        return 0;
    }
    return -1;
}

static int nvme_port_start(nvme_ctrl_t* ctrl) {
    uint32_t cc;

    cc = mmio_read32(ctrl->mmio, NVME_REG_CC);
    cc &= ~NVME_CC_EN;
    mmio_write32(ctrl->mmio, NVME_REG_CC, cc);
    if (nvme_wait_ready(ctrl, 0u) != 0) {
        return -1;
    }

    mmio_write32(
        ctrl->mmio,
        NVME_REG_AQA,
        ((uint32_t)(ctrl->adminq.depth - 1u) << NVME_AQA_ACQS_SHIFT) |
        ((uint32_t)(ctrl->adminq.depth - 1u) << NVME_AQA_ASQS_SHIFT)
    );
    mmio_write64(ctrl->mmio, NVME_REG_ASQ, ctrl->adminq.sq_phys);
    mmio_write64(ctrl->mmio, NVME_REG_ACQ, ctrl->adminq.cq_phys);

    cc = 0u;
    cc |= NVME_CC_CSS_NVM;
    cc |= (uint32_t)((ctrl->page_shift - 12u) << NVME_CC_MPS_SHIFT);
    cc |= (6u << NVME_CC_IOSQES_SHIFT);
    cc |= (4u << NVME_CC_IOCQES_SHIFT);
    mmio_write32(ctrl->mmio, NVME_REG_CC, cc | NVME_CC_EN);
    return nvme_wait_ready(ctrl, 1u);
}

static int nvme_port_reset(nvme_ctrl_t* ctrl) {
    uint32_t cc = mmio_read32(ctrl->mmio, NVME_REG_CC);
    cc &= ~NVME_CC_EN;
    mmio_write32(ctrl->mmio, NVME_REG_CC, cc);
    return nvme_wait_ready(ctrl, 0u);
}

static int nvme_register_namespace(nvme_ctrl_t* ctrl, uint32_t nsid, const nvme_id_ns_t* id_ns) {
    nvme_namespace_ctx_t* ns;
    uint32_t lbaf_index;
    uint32_t block_size;
    uint64_t nsze;
    uint64_t size_bytes;
    uint32_t disk_id;
    uint64_t block_count;

    if (!ctrl || !id_ns || nsid == 0u) {
        return -1;
    }
    if (g_ns_count >= NVME_MAX_NAMESPACES) {
        return -1;
    }

    lbaf_index = (uint32_t)(id_ns->flbas & NVME_NS_FLBAS_LBA_MASK);
    if (lbaf_index >= 64u) {
        return -1;
    }

    block_size = 1u << id_ns->lbaf[lbaf_index].ds;
    if (block_size == 0u || block_size > NVME_PAGE_SIZE) {
        return -1;
    }
    if ((NVME_PAGE_SIZE % block_size) != 0u) {
        return -1;
    }

    nsze = id_ns->nsze;
    if (nsze == 0u) {
        return -1;
    }

    size_bytes = nsze * (uint64_t)block_size;
    if (size_bytes == 0u) {
        return -1;
    }

    ns = &ctrl->namespaces[ctrl->namespace_count];
    mem_zero(ns, sizeof(*ns));
    ns->in_use = 1u;
    ns->ctrl_index = (uint32_t)(ctrl - g_ctrls);
    ns->nsid = nsid;
    ns->block_size = block_size;
    ns->read_only = (id_ns->nsattr & NVME_NS_ATTR_RO) ? 1u : 0u;
    ns->block_count = nsze;
    ns->size_bytes = size_bytes;
    ctrl->namespace_count++;
    g_ns_count++;

    block_count = nsze;
    if (blockio_register_window_disk(
            "storage.nvme",
            &g_nvme_backend_ops,
            ns,
            size_bytes,
            block_size,
            0u,
            block_count,
            0u,
            ns->read_only,
            &disk_id
        ) != 0) {
        ns->in_use = 0u;
        ctrl->namespace_count--;
        g_ns_count--;
        return -1;
    }

    return 0;
}

static int nvme_init_controller(nvme_ctrl_t* ctrl, uint8_t bus, uint8_t slot, uint8_t func, uint16_t device_id) {
    uint32_t bar0;
    uint32_t bar1;
    uint64_t mmio_base;
    uint32_t requested_queues;
    uint32_t max_queue_entries;
    uint16_t queue_depth;
    uint32_t nsids[NVME_IDENTIFY_NAMESPACE_LIST_ENTRIES];
    uint32_t active_count = 0u;
    uint8_t init_done = 0u;

    if (!ctrl) {
        return -1;
    }

    mem_zero(ctrl, sizeof(*ctrl));
    ctrl->in_use = 1u;
    ctrl->present = 1u;
    ctrl->pci_bus = bus;
    ctrl->pci_slot = slot;
    ctrl->pci_func = func;
    ctrl->device_id = device_id;

    bar0 = pci_config_read32(bus, slot, func, 0x10u);
    if ((bar0 & 0x1u) != 0u) {
        return -1;
    }
    if ((bar0 & 0x6u) == 0x2u) {
        bar1 = pci_config_read32(bus, slot, func, 0x14u);
        mmio_base = ((uint64_t)bar1 << 32) | (uint64_t)(bar0 & 0xFFFFFFF0u);
    } else {
        mmio_base = (uint64_t)(bar0 & 0xFFFFFFF0u);
    }
    if (mmio_base == 0u) {
        return -1;
    }

    pci_config_write16(bus, slot, func, 0x04u, (uint16_t)(pci_config_read16(bus, slot, func, 0x04u) | 0x0006u));
    ctrl->mmio = (volatile uint8_t*)paging_phys_to_ptr(mmio_base);
    if (!ctrl->mmio) {
        return -1;
    }
    ctrl->cap = mmio_read64(ctrl->mmio, NVME_REG_CAP);
    ctrl->doorbell_stride = 4u << nvme_cap_strd(ctrl->cap);
    ctrl->page_shift = 12u + nvme_cap_mpsmin(ctrl->cap);
    if (ctrl->page_shift != 12u) {
        return -1;
    }

    max_queue_entries = nvme_cap_mqes(ctrl->cap) + 1u;
    if (max_queue_entries == 0u) {
        return -1;
    }
    if (max_queue_entries > NVME_IO_QUEUE_DEPTH) {
        max_queue_entries = NVME_IO_QUEUE_DEPTH;
    }
    if (max_queue_entries < 2u) {
        return -1;
    }
    ctrl->max_queue_entries = max_queue_entries;
    queue_depth = (uint16_t)max_queue_entries;
    if (queue_depth > NVME_ADMIN_QUEUE_DEPTH) {
        queue_depth = NVME_ADMIN_QUEUE_DEPTH;
    }
    if (queue_depth < 2u) {
        return -1;
    }

    if (nvme_queue_init(&ctrl->adminq, 0u, queue_depth) != 0) {
        return -1;
    }
    if (nvme_queue_init(&ctrl->ioq, 1u, queue_depth) != 0) {
        nvme_queue_reset(&ctrl->adminq);
        return -1;
    }

    mmio_write32(ctrl->mmio, NVME_REG_INTMS, 0xFFFFFFFFu);
    mmio_write32(ctrl->mmio, NVME_REG_INTMC, 0xFFFFFFFFu);

    if (nvme_port_reset(ctrl) != 0) {
        goto fail;
    }

    if (nvme_port_start(ctrl) != 0) {
        goto fail;
    }

    requested_queues = 1u;
    (void)nvme_set_number_of_queues(ctrl, requested_queues);
    if (nvme_create_io_completion_queue(ctrl, 1u, queue_depth) != 0) {
        goto fail;
    }
    if (nvme_create_io_submission_queue(ctrl, 1u, queue_depth, 1u) != 0) {
        goto fail;
    }

    if (nvme_identify_ns_active_list(ctrl, nsids, NVME_IDENTIFY_NAMESPACE_LIST_ENTRIES, &active_count) != 0) {
        active_count = 0u;
    }

    for (uint32_t i = 0u; i < active_count; i++) {
        nvme_id_ns_t id_ns;
        uint32_t nsid = nsids[i];

        mem_zero(&id_ns, sizeof(id_ns));
        if (nvme_identify_ns(ctrl, nsid, &id_ns) != 0) {
            continue;
        }
        if (id_ns.nsze == 0u) {
            continue;
        }
        if (nvme_register_namespace(ctrl, nsid, &id_ns) != 0) {
            continue;
        }
    }

    if (ctrl->namespace_count == 0u) {
        nvme_id_ns_t id_ns;

        mem_zero(&id_ns, sizeof(id_ns));
        if (nvme_identify_ns(ctrl, 1u, &id_ns) == 0 && id_ns.nsze != 0u) {
            if (nvme_register_namespace(ctrl, 1u, &id_ns) == 0) {
                init_done = 1u;
            }
        }
    } else {
        init_done = 1u;
    }

    if (!init_done) {
        goto fail;
    }

    ctrl->ready = 1u;
    return 0;

fail:
    nvme_queue_reset(&ctrl->ioq);
    nvme_queue_reset(&ctrl->adminq);
    ctrl->ready = 0u;
    return -1;
}

static int nvme_supports_device(uint8_t bus, uint8_t slot, uint8_t func) {
    pci_device_info_t info;

    if (pci_get_device_info(bus, slot, func, &info) != 0) {
        return 0;
    }
    return info.class_code == NVME_PCI_CLASS_STORAGE &&
           info.subclass == NVME_PCI_SUBCLASS_NVM &&
           info.prog_if == NVME_PCI_PROGIF_NVM;
}

uint32_t nvme_controller_count(void) {
    return g_ctrl_count;
}

uint32_t nvme_namespace_count(void) {
    return g_ns_count;
}

int nvme_init(void) {
    pci_device_info_t entries[128];
    uint32_t count = 0u;
    uint32_t registered = 0u;

    if (pci_scan_devices(entries, (uint32_t)(sizeof(entries) / sizeof(entries[0])), &count) < 0) {
        return -1;
    }

    for (uint32_t i = 0u; i < count && g_ctrl_count < NVME_MAX_CONTROLLERS; i++) {
        if (!nvme_supports_device(entries[i].bus, entries[i].slot, entries[i].func)) {
            continue;
        }
        if (nvme_init_controller(
                &g_ctrls[g_ctrl_count],
                entries[i].bus,
                entries[i].slot,
                entries[i].func,
                entries[i].device_id
            ) != 0) {
            continue;
        }
        g_ctrl_count++;
        registered++;
    }

    return registered > 0u ? 0 : -1;
}
