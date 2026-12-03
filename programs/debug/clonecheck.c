#include "../lib/myaos.h"
#include <stdint.h>

#define CLONE_STACK_SIZE 16384u

#define LINUX_SIGCHLD 17u
#define LINUX_CLONE_VM 0x00000100u
#define LINUX_CLONE_SIGHAND 0x00000800u
#define LINUX_CLONE_THREAD 0x00010000u

typedef struct {
    uint32_t parent_magic;
    uint32_t child_magic;
} clone_shared_t;

static inline int64_t linux_syscall6(
    uint64_t number,
    uint64_t arg0,
    uint64_t arg1,
    uint64_t arg2,
    uint64_t arg3,
    uint64_t arg4,
    uint64_t arg5
) {
    uint64_t ret;
    register uint64_t r10 __asm__("r10") = arg3;
    register uint64_t r8 __asm__("r8") = arg4;
    register uint64_t r9 __asm__("r9") = arg5;

    __asm__ __volatile__(
        "syscall"
        : "=a"(ret)
        : "a"(number), "D"(arg0), "S"(arg1), "d"(arg2), "r"(r10), "r"(r8), "r"(r9)
        : "rcx", "r11", "memory"
    );
    return (int64_t)ret;
}

static int run_linux_child_tests(void) {
    clone_shared_t* shared;
    uint8_t* thread_stack;
    uint8_t* shared_stack;
    int32_t thread_tid = -1;
    int32_t shared_pid = -1;
    int32_t exit_code = 0;
    int64_t rc;

    shared = (clone_shared_t*)mya_mem_map(sizeof(*shared), MYAOS_MEM_MAP_WRITABLE);
    if (!shared) {
        mya_putln("clonecheck: shared map failed");
        return 1;
    }
    thread_stack = (uint8_t*)mya_mem_map(CLONE_STACK_SIZE, MYAOS_MEM_MAP_WRITABLE);
    if (!thread_stack) {
        mya_putln("clonecheck: thread stack map failed");
        return 1;
    }
    shared_stack = (uint8_t*)mya_mem_map(CLONE_STACK_SIZE, MYAOS_MEM_MAP_WRITABLE);
    if (!shared_stack) {
        mya_putln("clonecheck: shared-vm stack map failed");
        return 1;
    }

    shared->parent_magic = 0x12345678u;
    shared->child_magic = 0u;

    rc = linux_syscall6(
        56u,
        (uint64_t)(LINUX_CLONE_VM | LINUX_CLONE_THREAD | LINUX_CLONE_SIGHAND),
        (uint64_t)(uintptr_t)(thread_stack + CLONE_STACK_SIZE),
        0u,
        0u,
        0u,
        0u
    );
    if (rc < 0) {
        mya_putln("clonecheck: thread clone failed");
        return 1;
    }
    if (rc == 0) {
        if (shared->parent_magic != 0x12345678u) {
            mya_putln("clonecheck: thread shared vm read failed");
            mya_proc_exit(1);
        }
        shared->child_magic = 0x87654321u;
        mya_proc_exit(0);
    }

    thread_tid = (int32_t)rc;
    if (mya_thread_join(thread_tid, &exit_code) != 0 || exit_code != 0) {
        mya_putln("clonecheck: thread join failed");
        return 1;
    }
    if (shared->child_magic != 0x87654321u) {
        mya_putln("clonecheck: thread shared vm write failed");
        return 1;
    }

    mya_putln("clonecheck: thread clone ok");

    shared->parent_magic = 0x0badc0deu;
    shared->child_magic = 0u;

    rc = linux_syscall6(
        56u,
        (uint64_t)(LINUX_CLONE_VM | LINUX_SIGCHLD),
        (uint64_t)(uintptr_t)(shared_stack + CLONE_STACK_SIZE),
        0u,
        0u,
        0u,
        0u
    );
    if (rc < 0) {
        mya_putln("clonecheck: shared-vm clone failed");
        return 1;
    }
    if (rc == 0) {
        if (shared->parent_magic != 0x0badc0deu) {
            mya_putln("clonecheck: shared-vm read failed");
            mya_proc_exit(1);
        }
        shared->child_magic = 0xfeedfaceu;
        mya_proc_exit(0);
    }

    shared_pid = (int32_t)rc;
    if (mya_proc_wait(shared_pid, &exit_code) != 0 || exit_code != 0) {
        mya_putln("clonecheck: shared-vm wait failed");
        return 1;
    }
    if (shared->child_magic != 0xfeedfaceu) {
        mya_putln("clonecheck: shared-vm write failed");
        return 1;
    }

    mya_putln("clonecheck: shared-vm clone ok");
    mya_putln("clonecheck: ok");
    return 0;
}

int program_main(int argc, char** argv) {
    myaos_spawn_opts_t opts;
    int32_t pid = -1;
    int32_t exit_code = 0;
    const char* child_argv[3];
    const char* self_path = "/bin/clonecheck.elf";

    if (argc >= 2 && mya_streq(argv[1], "--linux-child")) {
        return run_linux_child_tests();
    }

    if (argc >= 1 && argv && argv[0] && argv[0][0] != '\0') {
        self_path = argv[0];
    }

    opts.flags = MYAOS_SPAWN_LINUX;
    opts.stdout_append = 0u;
    opts.priority = 0u;
    opts.reserved0 = 0u;
    opts.cpu_limit_ticks = 0u;
    opts.stdout_path[0] = '\0';
    child_argv[0] = self_path;
    child_argv[1] = "--linux-child";
    child_argv[2] = NULL;
    if (mya_proc_spawn_ex(self_path, 2, child_argv, &opts, &pid) != 0 || pid <= 0) {
        mya_putln("clonecheck: failed to spawn linux child");
        return 1;
    }

    if (mya_proc_wait(pid, &exit_code) != 0 || exit_code != 0) {
        mya_putln("clonecheck: linux child failed");
        return 1;
    }

    return 0;
}
