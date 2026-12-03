BITS 64

GLOBAL mya_atomic_fence
GLOBAL mya_atomic_load_u32
GLOBAL mya_atomic_store_u32
GLOBAL mya_atomic_fetch_add_u32
GLOBAL mya_atomic_add_fetch_u32
GLOBAL mya_atomic_test_and_set_u32
GLOBAL mya_atomic_clear_u32
GLOBAL mya_atomic_compare_exchange_u8

SECTION .text

mya_atomic_fence:
    db 0x0F, 0xAE, 0xF0
    ret

mya_atomic_load_u32:
    db 0x8B, 0x07
    ret

mya_atomic_store_u32:
    db 0x89, 0x37
    db 0x0F, 0xAE, 0xF0
    ret

mya_atomic_fetch_add_u32:
    db 0x89, 0xF0
    db 0xF0, 0x0F, 0xC1, 0x07
    ret

mya_atomic_add_fetch_u32:
    db 0x89, 0xF0
    db 0xF0, 0x0F, 0xC1, 0x07
    db 0x01, 0xF0
    ret

mya_atomic_test_and_set_u32:
    db 0xB8, 0x01, 0x00, 0x00, 0x00
    db 0x87, 0x07
    ret

mya_atomic_clear_u32:
    db 0xC7, 0x07, 0x00, 0x00, 0x00, 0x00
    db 0x0F, 0xAE, 0xF0
    ret

mya_atomic_compare_exchange_u8:
    db 0x8A, 0x06
    db 0xF0, 0x0F, 0xB0, 0x17
    jz .mya_atomic_compare_exchange_u8_ok
    db 0x88, 0x06
    xor eax, eax
    ret
.mya_atomic_compare_exchange_u8_ok:
    mov eax, 1
    ret
