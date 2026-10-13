#include "myaos.h"

int main(int argc, char** argv);
__attribute__((weak)) int __mya_libc_import_init(void);

int program_main(int argc, char** argv) {
    if (__mya_libc_import_init) {
        if (__mya_libc_import_init() != 0) {
            mya_putln("mcc runtime: libc.so init failed");
            mya_proc_exit(127);
            return 127;
        }
    }
    int code = main(argc, argv);
    mya_proc_exit(code);
    return code;
}
