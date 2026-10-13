#include "../lib/myaos.h"
/*it is just one syscall*/
int program_main(int argc, char** argv) {
    int rc;

    (void)argc;
    (void)argv;
    rc = mya_reboot();
    if (rc != 0) {
        mya_putln("restart: sync failed, reboot cancelled");
        return 1;
    }
    return 0;
}
