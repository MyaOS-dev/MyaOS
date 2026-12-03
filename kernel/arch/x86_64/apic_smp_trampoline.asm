BITS 16

GLOBAL apic_smp_trampoline_start
GLOBAL apic_smp_trampoline_end
GLOBAL apic_smp_trampoline_cr3_ptr
GLOBAL apic_smp_trampoline_entry_ptr
GLOBAL apic_smp_trampoline_stack_ptr

SECTION .text

%define AP_TRAMP_PHYS_BASE     0x8000
%define AP_TRAMP_PM_OFFSET     0x40
%define AP_TRAMP_LM_OFFSET     0x80
%define AP_TRAMP_DATA_OFFSET   0x180
%define AP_TRAMP_GDT_OFFSET    0x200
%define AP_TRAMP_GDTR_OFFSET   0x228

%define AP_TRAMP_CR3_OFF       (AP_TRAMP_DATA_OFFSET + 0x00)
%define AP_TRAMP_ENTRY_OFF     (AP_TRAMP_DATA_OFFSET + 0x08)
%define AP_TRAMP_STACK_OFF     (AP_TRAMP_DATA_OFFSET + 0x10)
%define AP_TRAMP_CR3_ADDR      (AP_TRAMP_PHYS_BASE + AP_TRAMP_DATA_OFFSET + 0x00)
%define AP_TRAMP_ENTRY_ADDR    (AP_TRAMP_PHYS_BASE + AP_TRAMP_DATA_OFFSET + 0x08)
%define AP_TRAMP_STACK_ADDR    (AP_TRAMP_PHYS_BASE + AP_TRAMP_DATA_OFFSET + 0x10)
%define AP_TRAMP_GDTR_ADDR     (AP_TRAMP_PHYS_BASE + AP_TRAMP_GDTR_OFFSET)
%define AP_TRAMP_LM_ADDR       (AP_TRAMP_PHYS_BASE + AP_TRAMP_LM_OFFSET)
%define AP_TRAMP_GDT_ADDR      (AP_TRAMP_PHYS_BASE + AP_TRAMP_GDT_OFFSET)

apic_smp_trampoline_start:
    cli
    cld
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7c00
    lgdt [AP_TRAMP_GDTR_ADDR]
    mov eax, cr0
    or eax, 0x00000001
    mov cr0, eax
    jmp 0x08:AP_TRAMP_PM_OFFSET

times AP_TRAMP_PM_OFFSET - ($ - apic_smp_trampoline_start) db 0

BITS 32
ap_tramp_pm_entry:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov ss, ax

    mov eax, [AP_TRAMP_CR3_OFF]
    mov cr3, eax

    mov eax, cr4
    or eax, 0x00000020
    mov cr4, eax

    mov ecx, 0xC0000080
    rdmsr
    or eax, 0x00000100
    wrmsr

    mov eax, cr0
    or eax, 0x80000000
    mov cr0, eax
    jmp 0x18:AP_TRAMP_LM_ADDR

times AP_TRAMP_LM_OFFSET - ($ - apic_smp_trampoline_start) db 0

BITS 64
ap_tramp_lm_entry:
    mov ax, 0x20
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov fs, ax
    mov gs, ax

    mov rax, [abs AP_TRAMP_STACK_ADDR]
    mov rsp, rax
    and rsp, -16

    mov rax, [abs AP_TRAMP_ENTRY_ADDR]
    test rax, rax
    jz ap_tramp_hang
    call rax

ap_tramp_hang:
    cli
.halt:
    hlt
    jmp .halt

times AP_TRAMP_DATA_OFFSET - ($ - apic_smp_trampoline_start) db 0

apic_smp_trampoline_cr3_ptr:
    dq 0
apic_smp_trampoline_entry_ptr:
    dq 0
apic_smp_trampoline_stack_ptr:
    dq 0

times AP_TRAMP_GDT_OFFSET - ($ - apic_smp_trampoline_start) db 0

ap_tramp_gdt:
    dq 0x0000000000000000
    dq 0x00CF9A008000FFFF
    dq 0x00CF92008000FFFF
    dq 0x00AF9A000000FFFF
    dq 0x00CF92000000FFFF

times AP_TRAMP_GDTR_OFFSET - ($ - apic_smp_trampoline_start) db 0

ap_tramp_gdtr:
    dw (5 * 8) - 1
    dd AP_TRAMP_GDT_ADDR

apic_smp_trampoline_end:
