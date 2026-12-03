#include <stddef.h>
#include "myaos/syscall.h"

_Static_assert(MYAOS_ABI_VERSION_MAJOR == 1u, "v1 major ABI changed");
_Static_assert(MYAOS_ABI_VERSION_MINOR >= 19u, "Windows foundation ABI requires 1.19+");
_Static_assert(MYAOS_SYS_THREAD_SET_GS == 124, "last frozen syscall changed");
_Static_assert(MYAOS_SYS_MEM_MAP_EX == 125, "mem_map_ex must be append-only");
_Static_assert(MYAOS_SYS_MEM_PROTECT == 126, "mem_protect must be append-only");
_Static_assert(MYAOS_SYS_MEM_QUERY == 127, "mem_query must be append-only");
_Static_assert(MYAOS_SYS_THREAD_SET_FS == 128, "thread_set_fs must be append-only");
_Static_assert(MYAOS_SYS_RANDOM == 129, "random must be append-only");
_Static_assert(MYAOS_SYS_WAIT_ADDRESS == 130, "wait_address must be append-only");
_Static_assert(MYAOS_SYS_WAKE_ADDRESS == 131, "wake_address must be append-only");

_Static_assert(sizeof(myaos_mem_map_ex_t) == 40u, "myaos_mem_map_ex_t ABI changed");
_Static_assert(offsetof(myaos_mem_map_ex_t, size) == 0u, "size must be first");
_Static_assert(offsetof(myaos_mem_map_ex_t, version) == 4u, "version ABI changed");
_Static_assert(offsetof(myaos_mem_map_ex_t, flags) == 8u, "flags ABI changed");
_Static_assert(offsetof(myaos_mem_map_ex_t, protection) == 12u, "protection ABI changed");
_Static_assert(offsetof(myaos_mem_map_ex_t, address) == 16u, "address ABI changed");
_Static_assert(offsetof(myaos_mem_map_ex_t, length) == 24u, "length ABI changed");
_Static_assert(offsetof(myaos_mem_map_ex_t, reserved1) == 32u, "extension tail changed");

_Static_assert(sizeof(myaos_mem_query_t) == 40u, "myaos_mem_query_t ABI changed");
_Static_assert(offsetof(myaos_mem_query_t, size) == 0u, "size must be first");
_Static_assert(offsetof(myaos_mem_query_t, version) == 4u, "version ABI changed");
_Static_assert(offsetof(myaos_mem_query_t, state) == 8u, "state ABI changed");
_Static_assert(offsetof(myaos_mem_query_t, protection) == 12u, "protection ABI changed");
_Static_assert(offsetof(myaos_mem_query_t, base) == 16u, "base ABI changed");
_Static_assert(offsetof(myaos_mem_query_t, length) == 24u, "length ABI changed");
_Static_assert(offsetof(myaos_mem_query_t, reserved1) == 32u, "extension tail changed");

int main(void) { return 0; }
