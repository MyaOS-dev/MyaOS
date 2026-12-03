#include "../lib/myaos.h"

int program_main(int argc, char** argv) {
    int rc;

    (void)argc;
    (void)argv;
    rc = mya_shutdown();
    if (rc != 0) {
        mya_putln("poweroff: sync failed, shutdown cancelled");
        return 1;
    }
    return 0;
}
