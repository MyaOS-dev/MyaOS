#include "../lib/myaos.h"
#include <stdint.h>
/*it was one of the original programs in the MyaOS from my imagination*/
typedef enum {
    UPTIME_MODE_DEFAULT = 0,
    UPTIME_MODE_TICKS = 1,
    UPTIME_MODE_SECONDS = 2,
} uptime_mode_t;

static void print_usage(void) {
    mya_putln("usage: uptime [--ticks|--seconds]");
}

static int parse_mode(int argc, char** argv, uptime_mode_t* out_mode) {
    if (!out_mode) {
        return -1;
    }
    *out_mode = UPTIME_MODE_DEFAULT;
    if (argc < 2 || !argv[1]) {
        return 0;
    }
    if (mya_streq(argv[1], "--ticks")) {
        *out_mode = UPTIME_MODE_TICKS;
        return 0;
    }
    if (mya_streq(argv[1], "--seconds")) {
        *out_mode = UPTIME_MODE_SECONDS;
        return 0;
    }
    if (mya_streq(argv[1], "-h") || mya_streq(argv[1], "--help")) {
        print_usage();
        return 1;
    }
    return -1;
}

static void put_2d(uint32_t value) {
    if (value < 10u) {
        mya_puts("0");
    }
    mya_put_u32(value);
}

static void print_hhmmss(uint64_t total_seconds) {
    uint64_t days = total_seconds / 86400u;
    uint32_t hours = (uint32_t)((total_seconds / 3600u) % 24u);
    uint32_t mins = (uint32_t)((total_seconds / 60u) % 60u);
    uint32_t secs = (uint32_t)(total_seconds % 60u);

    if (days > 0u) {
        mya_put_u64(days);
        mya_puts("d ");
    }
    put_2d(hours);
    mya_puts(":");
    put_2d(mins);
    mya_puts(":");
    put_2d(secs);
}

int program_main(int argc, char** argv) {
    myaos_sched_info_t sched;
    uptime_mode_t mode = UPTIME_MODE_DEFAULT;
    uint64_t ticks = 0u;
    uint32_t hz = 0u;
    uint64_t seconds = 0u;
    int sched_ok = 0;
    int parse_rc = parse_mode(argc, argv, &mode);

    if (parse_rc > 0) {
        return 0;
    }
    if (parse_rc < 0) {
        print_usage();
        return 1;
    }

    sched_ok = (mya_sched_info(&sched) == 0);
    if (sched_ok) {
        ticks = sched.timer_ticks;
        hz = sched.timer_hz;
    } else {
        ticks = mya_time_ticks();
        hz = mya_time_freq();
    }
    if (hz == 0u) {
        hz = 1u;
    }
    seconds = ticks / (uint64_t)hz;

    if (mode == UPTIME_MODE_TICKS) {
        mya_put_u64(ticks);
        mya_puts("\n");
        return 0;
    }
    if (mode == UPTIME_MODE_SECONDS) {
        mya_put_u64(seconds);
        mya_puts("\n");
        return 0;
    }

    mya_puts("uptime: ");
    print_hhmmss(seconds);
    mya_puts("\n");

    mya_puts("ticks: ");
    mya_put_u64(ticks);
    mya_puts("  hz: ");
    mya_put_u32(hz);
    mya_puts("\n");

    if (sched_ok) {
        mya_puts("procs: ");
        mya_put_u32(sched.process_count);
        mya_puts("  current_pid: ");
        mya_put_u32(sched.current_pid);
        mya_puts("\n");
    }

    return 0;
}
