#include "keyboard.h"
#include "console.h"
#include "device.h"
#include "scheduler.h"
#include "timer.h"
#include <stddef.h>
#include <stdint.h>

typedef uint64_t efi_status_t;

typedef struct {
    uint16_t scan_code;
    uint16_t unicode_char;
} efi_input_key_t;

typedef struct {
    uint32_t shift_state;
    uint8_t toggle_state;
} efi_key_state_t;

typedef struct {
    efi_input_key_t key;
    efi_key_state_t state;
} efi_key_data_t;

typedef struct efi_simple_text_input_protocol efi_simple_text_input_protocol_t;
typedef struct efi_simple_text_input_ex_protocol efi_simple_text_input_ex_protocol_t;

typedef efi_status_t (__attribute__((ms_abi)) *efi_read_key_stroke_t)(
    efi_simple_text_input_protocol_t* this_ptr,
    efi_input_key_t* out_key
);

typedef efi_status_t (__attribute__((ms_abi)) *efi_read_key_stroke_ex_t)(
    efi_simple_text_input_ex_protocol_t* this_ptr,
    efi_key_data_t* out_key_data
);

#define EFI_STATUS_SUCCESS 0ull
#define EFI_SHIFT_STATE_VALID 0x80000000u
#define EFI_SHIFT_RIGHT_SHIFT_PRESSED 0x00000001u
#define EFI_SHIFT_LEFT_SHIFT_PRESSED 0x00000002u
#define EFI_SHIFT_RIGHT_CONTROL_PRESSED 0x00000004u
#define EFI_SHIFT_LEFT_CONTROL_PRESSED 0x00000008u
#define EFI_SHIFT_RIGHT_ALT_PRESSED 0x00000010u
#define EFI_SHIFT_LEFT_ALT_PRESSED 0x00000020u
#define EFI_SHIFT_RIGHT_LOGO_PRESSED 0x00000040u
#define EFI_SHIFT_LEFT_LOGO_PRESSED 0x00000080u

#define EFI_SCAN_UP 0x0001u
#define EFI_SCAN_DOWN 0x0002u
#define EFI_SCAN_RIGHT 0x0003u
#define EFI_SCAN_LEFT 0x0004u
#define EFI_SCAN_HOME 0x0005u
#define EFI_SCAN_END 0x0006u
#define EFI_SCAN_INSERT 0x0007u
#define EFI_SCAN_DELETE 0x0008u
#define EFI_SCAN_PAGE_UP 0x0009u
#define EFI_SCAN_PAGE_DOWN 0x000Au
#define EFI_SCAN_F1 0x000Bu
#define EFI_SCAN_F2 0x000Cu
#define EFI_SCAN_F3 0x000Du
#define EFI_SCAN_F4 0x000Eu
#define EFI_SCAN_F5 0x000Fu
#define EFI_SCAN_F6 0x0010u
#define EFI_SCAN_ESC 0x0017u

#define I8042_DATA_PORT 0x60u
#define I8042_STATUS_PORT 0x64u
#define I8042_COMMAND_PORT 0x64u
#define I8042_STATUS_OUTPUT_FULL 0x01u
#define I8042_STATUS_INPUT_FULL 0x02u
#define I8042_CONFIG_PORT1_IRQ 0x01u
#define I8042_CONFIG_PORT1_CLOCK_DISABLE 0x10u
#define I8042_CONFIG_TRANSLATION 0x40u
#define I8042_CMD_READ_CONFIG 0x20u
#define I8042_CMD_WRITE_CONFIG 0x60u
#define I8042_CMD_ENABLE_PORT1 0xAEu
#define I8042_WAIT_SPINS 100000u
#define I8042_FLUSH_LIMIT 64u
#define PS2_KBD_CMD_ENABLE_SCANNING 0xF4u

static inline uint8_t port_in8(uint16_t port) {
    uint8_t value;
    __asm__ __volatile__("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static inline void port_out8(uint16_t port, uint8_t value) {
    __asm__ __volatile__("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline void cpu_relax(void) {
    __asm__ __volatile__("pause");
}

static const char keymap[128] = {
    [0x02] = '1', [0x03] = '2', [0x04] = '3', [0x05] = '4', [0x06] = '5',
    [0x07] = '6', [0x08] = '7', [0x09] = '8', [0x0A] = '9', [0x0B] = '0',
    [0x0C] = '-', [0x0D] = '=',

    [0x0F] = '\t',
    [0x0E] = '\b',
    [0x1C] = '\n',

    [0x10] = 'q', [0x11] = 'w', [0x12] = 'e', [0x13] = 'r', [0x14] = 't',
    [0x15] = 'y', [0x16] = 'u', [0x17] = 'i', [0x18] = 'o', [0x19] = 'p',
    [0x1A] = '[', [0x1B] = ']',
    [0x1E] = 'a', [0x1F] = 's', [0x20] = 'd', [0x21] = 'f', [0x22] = 'g',
    [0x23] = 'h', [0x24] = 'j', [0x25] = 'k', [0x26] = 'l',
    [0x27] = ';', [0x28] = '\'', [0x29] = '`',
    [0x2B] = '\\',
    [0x2C] = 'z', [0x2D] = 'x', [0x2E] = 'c', [0x2F] = 'v', [0x30] = 'b',
    [0x31] = 'n', [0x32] = 'm',
    [0x33] = ',', [0x34] = '.', [0x35] = '/',

    [0x39] = ' ',
};

static const char keymap_shift[128] = {
    [0x02] = '!', [0x03] = '@', [0x04] = '#', [0x05] = '$', [0x06] = '%',
    [0x07] = '^', [0x08] = '&', [0x09] = '*', [0x0A] = '(', [0x0B] = ')',
    [0x0C] = '_', [0x0D] = '+',

    [0x0F] = '\t',
    [0x0E] = '\b',
    [0x1C] = '\n',

    [0x10] = 'Q', [0x11] = 'W', [0x12] = 'E', [0x13] = 'R', [0x14] = 'T',
    [0x15] = 'Y', [0x16] = 'U', [0x17] = 'I', [0x18] = 'O', [0x19] = 'P',
    [0x1A] = '{', [0x1B] = '}',
    [0x1E] = 'A', [0x1F] = 'S', [0x20] = 'D', [0x21] = 'F', [0x22] = 'G',
    [0x23] = 'H', [0x24] = 'J', [0x25] = 'K', [0x26] = 'L',
    [0x27] = ':', [0x28] = '"', [0x29] = '~',
    [0x2B] = '|',
    [0x2C] = 'Z', [0x2D] = 'X', [0x2E] = 'C', [0x2F] = 'V', [0x30] = 'B',
    [0x31] = 'N', [0x32] = 'M',
    [0x33] = '<', [0x34] = '>', [0x35] = '?',

    [0x39] = ' ',
};

static uint8_t left_shift_down;
static uint8_t right_shift_down;
static uint8_t left_ctrl_down;
static uint8_t right_ctrl_down;
static uint8_t left_alt_down;
static uint8_t right_alt_down;
static uint8_t left_gui_down;
static uint8_t right_gui_down;
static uint8_t extended_prefix;
static uint8_t keyboard_registered;
static uint8_t keyboard_hid_registered;
static uint8_t i8042_initialized;
static uint8_t i8042_seen_input;
static uint8_t uefi_keyboard_enabled;
static efi_simple_text_input_protocol_t* uefi_con_in;
static efi_read_key_stroke_t uefi_read_key_stroke;
static efi_simple_text_input_ex_protocol_t* uefi_con_in_ex;
static efi_read_key_stroke_ex_t uefi_read_key_stroke_ex;

#define KBD_TTY_MAX CONSOLE_TTY_MAX
#define KBD_CHAR_QUEUE_SIZE 128u
#define KBD_EVENT_QUEUE_SIZE 256u
#define SCANCODE_F1 0x3Bu
#define SCANCODE_F6 0x40u

static char g_char_queue[KBD_TTY_MAX][KBD_CHAR_QUEUE_SIZE];
static uint32_t g_char_head[KBD_TTY_MAX];
static uint32_t g_char_tail[KBD_TTY_MAX];

static myaos_input_key_event_t g_event_queue[KBD_TTY_MAX][KBD_EVENT_QUEUE_SIZE];
static uint32_t g_event_head[KBD_TTY_MAX];
static uint32_t g_event_tail[KBD_TTY_MAX];

static uint8_t g_key_down[MYAOS_INPUT_KEYBOARD_KEYS];
static uint8_t g_ctrl_c_pending[KBD_TTY_MAX];

static inline uint64_t irq_save_disable(void) {
    uint64_t flags;
    __asm__ __volatile__("pushfq; popq %0; cli" : "=r"(flags) : : "memory");
    return flags;
}

static inline void irq_restore(uint64_t flags) {
    if (flags & 0x200ull) {
        __asm__ __volatile__("sti" : : : "memory");
    }
}

static uint32_t keyboard_clamp_tty(uint32_t tty_index) {
    uint32_t tty_count = console_tty_count();

    if (tty_index >= KBD_TTY_MAX) {
        tty_index = 0u;
    }
    if (tty_count == 0u) {
        return 0u;
    }
    if (tty_index >= tty_count) {
        tty_index = 0u;
    }
    return tty_index;
}

static uint32_t keyboard_producer_tty_locked(void) {
    return keyboard_clamp_tty(console_tty_active());
}

static uint32_t keyboard_consumer_tty_locked(void) {
    uint32_t tty_index = scheduler_current_tty();

    if (tty_index == 0xFFFFFFFFu) {
        tty_index = console_tty_active();
    }
    return keyboard_clamp_tty(tty_index);
}

static uint8_t char_queue_is_empty(uint32_t tty_index) {
    return g_char_head[tty_index] == g_char_tail[tty_index];
}

static uint8_t char_queue_is_full(uint32_t tty_index) {
    return (uint32_t)((g_char_tail[tty_index] + 1u) % KBD_CHAR_QUEUE_SIZE) == g_char_head[tty_index];
}

static void char_queue_push(uint32_t tty_index, char c) {
    if (c == 0 || char_queue_is_full(tty_index)) {
        return;
    }
    g_char_queue[tty_index][g_char_tail[tty_index]] = c;
    g_char_tail[tty_index] = (uint32_t)((g_char_tail[tty_index] + 1u) % KBD_CHAR_QUEUE_SIZE);
}

static char char_queue_pop(uint32_t tty_index) {
    char c;

    if (char_queue_is_empty(tty_index)) {
        return 0;
    }
    c = g_char_queue[tty_index][g_char_head[tty_index]];
    g_char_head[tty_index] = (uint32_t)((g_char_head[tty_index] + 1u) % KBD_CHAR_QUEUE_SIZE);
    return c;
}

static void char_queue_drop_char(uint32_t tty_index, char target) {
    uint32_t out = g_char_head[tty_index];
    uint32_t in = g_char_head[tty_index];

    while (in != g_char_tail[tty_index]) {
        char c = g_char_queue[tty_index][in];
        in = (uint32_t)((in + 1u) % KBD_CHAR_QUEUE_SIZE);
        if (c == target) {
            continue;
        }
        g_char_queue[tty_index][out] = c;
        out = (uint32_t)((out + 1u) % KBD_CHAR_QUEUE_SIZE);
    }
    g_char_tail[tty_index] = out;
}

static uint8_t event_queue_is_empty(uint32_t tty_index) {
    return g_event_head[tty_index] == g_event_tail[tty_index];
}

static uint8_t event_queue_is_full(uint32_t tty_index) {
    return (uint32_t)((g_event_tail[tty_index] + 1u) % KBD_EVENT_QUEUE_SIZE) == g_event_head[tty_index];
}

static uint8_t event_queue_push(uint32_t tty_index, const myaos_input_key_event_t* ev) {
    if (!ev) {
        return 0u;
    }
    if (event_queue_is_full(tty_index)) {
        g_event_head[tty_index] = (uint32_t)((g_event_head[tty_index] + 1u) % KBD_EVENT_QUEUE_SIZE);
    }
    g_event_queue[tty_index][g_event_tail[tty_index]] = *ev;
    g_event_tail[tty_index] = (uint32_t)((g_event_tail[tty_index] + 1u) % KBD_EVENT_QUEUE_SIZE);
    return 1u;
}

static uint8_t event_queue_pop(uint32_t tty_index, myaos_input_key_event_t* out) {
    if (!out || event_queue_is_empty(tty_index)) {
        return 0u;
    }
    *out = g_event_queue[tty_index][g_event_head[tty_index]];
    g_event_head[tty_index] = (uint32_t)((g_event_head[tty_index] + 1u) % KBD_EVENT_QUEUE_SIZE);
    return 1u;
}

static uint8_t keyboard_modifiers(void) {
    uint8_t mods = 0u;

    if (left_shift_down || right_shift_down) {
        mods |= MYAOS_INPUT_MOD_SHIFT;
    }
    if (left_ctrl_down || right_ctrl_down) {
        mods |= MYAOS_INPUT_MOD_CTRL;
    }
    if (left_alt_down || right_alt_down) {
        mods |= MYAOS_INPUT_MOD_ALT;
    }
    if (left_gui_down || right_gui_down) {
        mods |= MYAOS_INPUT_MOD_GUI;
    }
    return mods;
}

static uint16_t keyboard_make_keycode(uint8_t code, uint8_t is_extended) {
    return (uint16_t)code | (is_extended ? 0x80u : 0u);
}

static uint8_t i8042_wait_input_clear(void) {
    for (uint32_t spin = 0u; spin < I8042_WAIT_SPINS; spin++) {
        if ((port_in8(I8042_STATUS_PORT) & I8042_STATUS_INPUT_FULL) == 0u) {
            return 1u;
        }
        cpu_relax();
    }
    return 0u;
}

static uint8_t i8042_wait_output_full(void) {
    for (uint32_t spin = 0u; spin < I8042_WAIT_SPINS; spin++) {
        if ((port_in8(I8042_STATUS_PORT) & I8042_STATUS_OUTPUT_FULL) != 0u) {
            return 1u;
        }
        cpu_relax();
    }
    return 0u;
}

static void i8042_flush_output(void) {
    for (uint32_t i = 0u; i < I8042_FLUSH_LIMIT; i++) {
        if ((port_in8(I8042_STATUS_PORT) & I8042_STATUS_OUTPUT_FULL) == 0u) {
            break;
        }
        (void)port_in8(I8042_DATA_PORT);
    }
}

static uint8_t i8042_write_command(uint8_t command) {
    if (!i8042_wait_input_clear()) {
        return 0u;
    }
    port_out8(I8042_COMMAND_PORT, command);
    return 1u;
}

static uint8_t i8042_write_data(uint8_t data) {
    if (!i8042_wait_input_clear()) {
        return 0u;
    }
    port_out8(I8042_DATA_PORT, data);
    return 1u;
}

static uint8_t i8042_read_data(uint8_t* out) {
    if (!out || !i8042_wait_output_full()) {
        return 0u;
    }
    *out = port_in8(I8042_DATA_PORT);
    return 1u;
}

static void i8042_drain_reply(void) {
    uint8_t reply;

    for (uint32_t i = 0u; i < 4u; i++) {
        if (!i8042_wait_output_full()) {
            break;
        }
        reply = port_in8(I8042_DATA_PORT);
        if (reply == 0xFAu || reply == 0xFEu) {
            break;
        }
    }
}

static uint8_t keyboard_i8042_init(void) {
    uint8_t config;

    if (i8042_initialized) {
        return 1u;
    }

    i8042_flush_output();
    if (!i8042_write_command(I8042_CMD_READ_CONFIG) || !i8042_read_data(&config)) {
        return 0u;
    }

    config |= I8042_CONFIG_PORT1_IRQ | I8042_CONFIG_TRANSLATION;
    config &= (uint8_t)~I8042_CONFIG_PORT1_CLOCK_DISABLE;
    if (!i8042_write_command(I8042_CMD_WRITE_CONFIG) || !i8042_write_data(config)) {
        return 0u;
    }
    if (!i8042_write_command(I8042_CMD_ENABLE_PORT1)) {
        return 0u;
    }
    if (i8042_write_data(PS2_KBD_CMD_ENABLE_SCANNING)) {
        i8042_drain_reply();
    }

    i8042_initialized = 1u;
    return 1u;
}

static uint8_t keyboard_modifiers_from_uefi_shift_state(uint32_t shift_state) {
    uint8_t mods = 0u;

    if ((shift_state & EFI_SHIFT_STATE_VALID) == 0u) {
        return keyboard_modifiers();
    }
    if ((shift_state & (EFI_SHIFT_LEFT_SHIFT_PRESSED | EFI_SHIFT_RIGHT_SHIFT_PRESSED)) != 0u) {
        mods |= MYAOS_INPUT_MOD_SHIFT;
    }
    if ((shift_state & (EFI_SHIFT_LEFT_CONTROL_PRESSED | EFI_SHIFT_RIGHT_CONTROL_PRESSED)) != 0u) {
        mods |= MYAOS_INPUT_MOD_CTRL;
    }
    if ((shift_state & (EFI_SHIFT_LEFT_ALT_PRESSED | EFI_SHIFT_RIGHT_ALT_PRESSED)) != 0u) {
        mods |= MYAOS_INPUT_MOD_ALT;
    }
    if ((shift_state & (EFI_SHIFT_LEFT_LOGO_PRESSED | EFI_SHIFT_RIGHT_LOGO_PRESSED)) != 0u) {
        mods |= MYAOS_INPUT_MOD_GUI;
    }
    return mods;
}

static uint16_t keyboard_keycode_from_ascii(uint16_t unicode_char) {
    char ascii;

    if (unicode_char > 0x7Fu) {
        return 0u;
    }
    ascii = (char)(uint8_t)unicode_char;
    if (ascii == '\r' || ascii == '\n') {
        return 0x1Cu;
    }
    if (ascii == '\b') {
        return 0x0Eu;
    }
    if (ascii == '\t') {
        return 0x0Fu;
    }
    if (ascii == ' ') {
        return 0x39u;
    }
    for (uint16_t code = 0u; code < 128u; code++) {
        if (keymap[code] == ascii || keymap_shift[code] == ascii) {
            return code;
        }
    }
    return 0u;
}

static uint16_t keyboard_keycode_from_uefi_scan(uint16_t scan_code) {
    switch (scan_code) {
    case EFI_SCAN_UP:
        return 0xC8u;
    case EFI_SCAN_DOWN:
        return 0xD0u;
    case EFI_SCAN_LEFT:
        return 0xCBu;
    case EFI_SCAN_RIGHT:
        return 0xCDu;
    case EFI_SCAN_HOME:
        return 0xC7u;
    case EFI_SCAN_END:
        return 0xCFu;
    case EFI_SCAN_INSERT:
        return 0xD2u;
    case EFI_SCAN_DELETE:
        return 0xD3u;
    case EFI_SCAN_PAGE_UP:
        return 0xC9u;
    case EFI_SCAN_PAGE_DOWN:
        return 0xD1u;
    case EFI_SCAN_F1:
        return SCANCODE_F1;
    case EFI_SCAN_F2:
        return (uint16_t)(SCANCODE_F1 + 1u);
    case EFI_SCAN_F3:
        return (uint16_t)(SCANCODE_F1 + 2u);
    case EFI_SCAN_F4:
        return (uint16_t)(SCANCODE_F1 + 3u);
    case EFI_SCAN_F5:
        return (uint16_t)(SCANCODE_F1 + 4u);
    case EFI_SCAN_F6:
        return SCANCODE_F6;
    case EFI_SCAN_ESC:
        return 0x01u;
    default:
        return 0u;
    }
}

static uint8_t keyboard_handle_uefi_key(uint16_t scan_code, uint16_t unicode_char, uint32_t shift_state) {
    uint32_t tty_index = keyboard_producer_tty_locked();
    uint8_t mods = keyboard_modifiers_from_uefi_shift_state(shift_state);
    uint8_t alt_on = (mods & MYAOS_INPUT_MOD_ALT) != 0u;
    uint16_t keycode = keyboard_keycode_from_uefi_scan(scan_code);
    uint32_t ascii = 0u;
    myaos_input_key_event_t ev;

    if (unicode_char == '\r') {
        unicode_char = '\n';
    }
    if (keycode == 0u) {
        keycode = keyboard_keycode_from_ascii(unicode_char);
    }

    if (unicode_char <= 0x7Fu) {
        ascii = (uint32_t)(uint8_t)unicode_char;
    }

    if (scan_code >= EFI_SCAN_F1 && scan_code <= EFI_SCAN_F6 && alt_on) {
        (void)console_tty_switch((uint32_t)(scan_code - EFI_SCAN_F1));
    }

    if (scan_code == EFI_SCAN_UP) {
        char_queue_push(tty_index, KEYBOARD_KEY_UP);
    } else if (scan_code == EFI_SCAN_DOWN) {
        char_queue_push(tty_index, KEYBOARD_KEY_DOWN);
    } else if (scan_code == EFI_SCAN_LEFT) {
        char_queue_push(tty_index, KEYBOARD_KEY_LEFT);
    } else if (scan_code == EFI_SCAN_RIGHT) {
        char_queue_push(tty_index, KEYBOARD_KEY_RIGHT);
    } else if ((mods & MYAOS_INPUT_MOD_CTRL) != 0u &&
               (unicode_char == 'c' || unicode_char == 'C')) {
        g_ctrl_c_pending[tty_index] = 1u;
        char_queue_push(tty_index, 0x03);
        ascii = 0x03u;
        keycode = 0x2Eu;
    } else if (ascii != 0u) {
        char_queue_push(tty_index, (char)(uint8_t)ascii);
    }

    if (keycode >= MYAOS_INPUT_KEYBOARD_KEYS) {
        keycode = 0u;
    }

    ev.keycode = keycode;
    ev.action = MYAOS_INPUT_KEY_EVENT_PRESS;
    ev.modifiers = mods;
    ev.ascii = ascii;
    ev.tick = timer_ticks();
    return event_queue_push(tty_index, &ev);
}

static uint32_t keyboard_pump_uefi_locked(void) {
    uint32_t emitted_events = 0u;

    if (!uefi_keyboard_enabled || i8042_seen_input) {
        return 0u;
    }

    if (uefi_con_in_ex != NULL && uefi_read_key_stroke_ex != NULL) {
        for (;;) {
            efi_key_data_t key_data;
            efi_status_t status = uefi_read_key_stroke_ex(uefi_con_in_ex, &key_data);
            if (status != EFI_STATUS_SUCCESS) {
                break;
            }
            emitted_events += keyboard_handle_uefi_key(
                key_data.key.scan_code,
                key_data.key.unicode_char,
                key_data.state.shift_state
            ) ? 1u : 0u;
        }
    } else if (uefi_con_in != NULL && uefi_read_key_stroke != NULL) {
        for (;;) {
            efi_input_key_t key;
            efi_status_t status = uefi_read_key_stroke(uefi_con_in, &key);
            if (status != EFI_STATUS_SUCCESS) {
                break;
            }
            emitted_events += keyboard_handle_uefi_key(key.scan_code, key.unicode_char, 0u) ? 1u : 0u;
        }
    }

    return emitted_events;
}

static uint32_t keyboard_pump_locked(void) {
    uint32_t emitted_events = 0u;

    while ((port_in8(I8042_STATUS_PORT) & I8042_STATUS_OUTPUT_FULL) != 0u) {
        uint8_t scancode = port_in8(I8042_DATA_PORT);
        uint8_t released;
        uint8_t code;
        uint8_t is_extended = 0u;
        uint16_t keycode;
        uint8_t action;
        uint8_t shift_on;
        uint8_t ctrl_on;
        uint32_t ascii = 0u;
        myaos_input_key_event_t ev;

        i8042_seen_input = 1u;

        if (scancode == 0xE0u) {
            extended_prefix = 1u;
            continue;
        }

        released = (uint8_t)(scancode & 0x80u);
        code = (uint8_t)(scancode & 0x7Fu);
        is_extended = extended_prefix;
        extended_prefix = 0u;
        keycode = keyboard_make_keycode(code, is_extended);
        if (keycode >= MYAOS_INPUT_KEYBOARD_KEYS) {
            continue;
        }

        if (!released) {
            action = g_key_down[keycode] ? MYAOS_INPUT_KEY_EVENT_REPEAT : MYAOS_INPUT_KEY_EVENT_PRESS;
            g_key_down[keycode] = 1u;
        } else {
            action = MYAOS_INPUT_KEY_EVENT_RELEASE;
            g_key_down[keycode] = 0u;
        }

        if (!is_extended && code == 0x2Au) {
            left_shift_down = (uint8_t)(released == 0u);
        } else if (!is_extended && code == 0x36u) {
            right_shift_down = (uint8_t)(released == 0u);
        } else if (!is_extended && code == 0x1Du) {
            left_ctrl_down = (uint8_t)(released == 0u);
        } else if (is_extended && code == 0x1Du) {
            right_ctrl_down = (uint8_t)(released == 0u);
        } else if (!is_extended && code == 0x38u) {
            left_alt_down = (uint8_t)(released == 0u);
        } else if (is_extended && code == 0x38u) {
            right_alt_down = (uint8_t)(released == 0u);
        } else if (is_extended && code == 0x5Bu) {
            left_gui_down = (uint8_t)(released == 0u);
        } else if (is_extended && code == 0x5Cu) {
            right_gui_down = (uint8_t)(released == 0u);
        }

        if (!released) {
            uint32_t tty_index = keyboard_producer_tty_locked();
            shift_on = (uint8_t)(left_shift_down || right_shift_down);
            ctrl_on = (uint8_t)(left_ctrl_down || right_ctrl_down);
            if (!is_extended &&
                action == MYAOS_INPUT_KEY_EVENT_PRESS &&
                (left_alt_down || right_alt_down) &&
                code >= SCANCODE_F1 && code <= SCANCODE_F6) {
                (void)console_tty_switch((uint32_t)(code - SCANCODE_F1));
            }

            if (is_extended) {
                if (code == 0x48u) {
                    char_queue_push(tty_index, KEYBOARD_KEY_UP);
                } else if (code == 0x50u) {
                    char_queue_push(tty_index, KEYBOARD_KEY_DOWN);
                } else if (code == 0x4Bu) {
                    char_queue_push(tty_index, KEYBOARD_KEY_LEFT);
                } else if (code == 0x4Du) {
                    char_queue_push(tty_index, KEYBOARD_KEY_RIGHT);
                }
            } else if (ctrl_on) {
                if (code == 0x2Eu) {
                    g_ctrl_c_pending[tty_index] = 1u;
                    char_queue_push(tty_index, 0x03);
                    ascii = 0x03u;
                }
            } else {
                char out = shift_on ? keymap_shift[code] : keymap[code];
                if (out != 0) {
                    char_queue_push(tty_index, out);
                    ascii = (uint32_t)(uint8_t)out;
                }
            }
        }

        ev.keycode = keycode;
        ev.action = action;
        ev.modifiers = keyboard_modifiers();
        ev.ascii = ascii;
        ev.tick = timer_ticks();
        if (event_queue_push(keyboard_producer_tty_locked(), &ev)) {
            emitted_events++;
        }
    }

    return emitted_events;
}

static uint32_t keyboard_pump(void) {
    uint64_t irq_flags = irq_save_disable();
    uint32_t emitted = keyboard_pump_locked();
    emitted += keyboard_pump_uefi_locked();
    irq_restore(irq_flags);
    return emitted;
}

void keyboard_init(boot_info_t* boot) {
    if (keyboard_registered) {
        return;
    }

    if (device_register(MYAOS_DEV_INPUT, "kbd0", "i8042", NULL, NULL, NULL) == 0) {
        keyboard_registered = 1;
    }
    (void)keyboard_i8042_init();

    if (boot != NULL && boot->boot_services_active != 0u) {
        uefi_con_in = (efi_simple_text_input_protocol_t*)(uintptr_t)boot->efi_con_in;
        uefi_read_key_stroke = (efi_read_key_stroke_t)(uintptr_t)boot->efi_read_key_stroke;
        uefi_con_in_ex = (efi_simple_text_input_ex_protocol_t*)(uintptr_t)boot->efi_con_in_ex;
        uefi_read_key_stroke_ex = (efi_read_key_stroke_ex_t)(uintptr_t)boot->efi_read_key_stroke_ex;
        uefi_keyboard_enabled = (uint8_t)(
            (uefi_con_in != NULL && uefi_read_key_stroke != NULL) ||
            (uefi_con_in_ex != NULL && uefi_read_key_stroke_ex != NULL)
        );
    }

    if (uefi_keyboard_enabled && !keyboard_hid_registered &&
        device_register(MYAOS_DEV_INPUT, "hidkbd0", "uefi-hid", NULL, NULL, NULL) == 0) {
        keyboard_hid_registered = 1;
    }
}

void keyboard_on_irq(void) {
    if (keyboard_pump() != 0u) {
        scheduler_notify_all(MYAOS_EVENT_INPUT_KEYBOARD);
    }
}

char keyboard_read_char(void) {
    uint64_t irq_flags;
    char c;
    uint32_t current_tty;
    uint32_t tty_index;
    uint32_t active_tty;

    (void)keyboard_pump();
    irq_flags = irq_save_disable();
    current_tty = scheduler_current_tty();
    tty_index = keyboard_consumer_tty_locked();
    c = char_queue_pop(tty_index);
    if (c == 0 && current_tty == 0xFFFFFFFFu) {
        active_tty = keyboard_clamp_tty(console_tty_active());
        if (active_tty != tty_index) {
            c = char_queue_pop(active_tty);
            tty_index = active_tty;
        }
    }
    if (c == 0x03) {
        g_ctrl_c_pending[tty_index] = 0u;
    }
    irq_restore(irq_flags);
    return c;
}

int keyboard_key_state(uint16_t keycode) {
    uint64_t irq_flags;
    int pressed;

    if (keycode >= MYAOS_INPUT_KEYBOARD_KEYS) {
        return -1;
    }

    (void)keyboard_pump();
    irq_flags = irq_save_disable();
    pressed = g_key_down[keycode] ? 1 : 0;
    irq_restore(irq_flags);
    return pressed;
}

int keyboard_keyboard_state(uint8_t* out_keys, uint32_t out_size) {
    uint64_t irq_flags;

    if (!out_keys || out_size < MYAOS_INPUT_KEYBOARD_KEYS) {
        return -1;
    }

    (void)keyboard_pump();
    irq_flags = irq_save_disable();
    for (uint32_t i = 0u; i < MYAOS_INPUT_KEYBOARD_KEYS; i++) {
        out_keys[i] = g_key_down[i];
    }
    irq_restore(irq_flags);
    return (int)MYAOS_INPUT_KEYBOARD_KEYS;
}

int keyboard_key_event_read(myaos_input_key_event_t* out_event) {
    uint64_t irq_flags;
    uint8_t ok;
    uint32_t current_tty;
    uint32_t tty_index;
    uint32_t active_tty;

    if (!out_event) {
        return -1;
    }

    (void)keyboard_pump();
    irq_flags = irq_save_disable();
    current_tty = scheduler_current_tty();
    tty_index = keyboard_consumer_tty_locked();
    ok = event_queue_pop(tty_index, out_event);
    if (!ok && current_tty == 0xFFFFFFFFu) {
        active_tty = keyboard_clamp_tty(console_tty_active());
        if (active_tty != tty_index) {
            ok = event_queue_pop(active_tty, out_event);
        }
    }
    irq_restore(irq_flags);
    return ok ? 1 : 0;
}

uint32_t keyboard_event_pending(void) {
    uint64_t irq_flags;
    uint32_t pending;
    uint32_t current_tty;
    uint32_t tty_index;
    uint32_t active_tty;

    (void)keyboard_pump();
    irq_flags = irq_save_disable();
    current_tty = scheduler_current_tty();
    tty_index = keyboard_consumer_tty_locked();
    if (g_event_tail[tty_index] >= g_event_head[tty_index]) {
        pending = g_event_tail[tty_index] - g_event_head[tty_index];
    } else {
        pending = KBD_EVENT_QUEUE_SIZE - g_event_head[tty_index] + g_event_tail[tty_index];
    }
    if (pending == 0u && current_tty == 0xFFFFFFFFu) {
        active_tty = keyboard_clamp_tty(console_tty_active());
        if (active_tty != tty_index) {
            if (g_event_tail[active_tty] >= g_event_head[active_tty]) {
                pending = g_event_tail[active_tty] - g_event_head[active_tty];
            } else {
                pending = KBD_EVENT_QUEUE_SIZE - g_event_head[active_tty] + g_event_tail[active_tty];
            }
        }
    }
    irq_restore(irq_flags);
    return pending;
}

uint8_t keyboard_take_ctrl_c(void) {
    uint64_t irq_flags;
    uint8_t had_ctrl_c;
    uint32_t current_tty;
    uint32_t tty_index;
    uint32_t active_tty;

    (void)keyboard_pump();
    irq_flags = irq_save_disable();
    current_tty = scheduler_current_tty();
    tty_index = keyboard_consumer_tty_locked();
    had_ctrl_c = g_ctrl_c_pending[tty_index];
    if (!had_ctrl_c && current_tty == 0xFFFFFFFFu) {
        active_tty = keyboard_clamp_tty(console_tty_active());
        if (active_tty != tty_index) {
            tty_index = active_tty;
            had_ctrl_c = g_ctrl_c_pending[tty_index];
        }
    }
    if (had_ctrl_c) {
        g_ctrl_c_pending[tty_index] = 0u;
        char_queue_drop_char(tty_index, 0x03);
    }
    irq_restore(irq_flags);
    return had_ctrl_c;
}

void keyboard_reboot(void) {
    while (port_in8(0x64) & 0x02u) {
    }

    port_out8(0x64, 0xFEu);
}
