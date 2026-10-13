#include "../lib/myaos.h"
/*yes yes... this is REALLY important right now... like coconut in TF2*/
int program_main(int argc, char** argv) {
    uint32_t uid;
    (void)argc;
    (void)argv;

    uid = mya_sec_whoami();
    mya_puts("uid=");
    mya_put_u32(uid);
    mya_puts("\n");
    return 0;
}
