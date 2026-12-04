[bits 32]
[extern kmain]
[global _start]

extern _stack_top
extern gdt_init

section .multiboot
align 8
header_start:
    dd 0xE85250D6                   ; magic
    dd 0                            ; architecture (0 = i386)
    dd header_start - header_end    ; total_length (header + checksum = 16 byte)
    dd -(0xE85250D6 + 0 + (header_start - header_end))       ; checksum

    align 8
    dd 0    ; type (0 = end tag)
    dd 0    ; flags
    dd 8    ; size
header_end:



section .text
_start:
; ==============================================================================
; NOTE TO SELF (READ THIS BEFORE YOU GO INSANE):
; If everything randomly starts to triple-fault:
; 1. Keep ESP setup FIRST. Do NOT swap stack and GDT initialization on a vibe.
; 2. Go check what the fuck you did to the GDT descriptors and segment registers!
; ==============================================================================


    cli
    mov [multiboot_info], ebx
    mov [multiboot_magic], eax
    
    mov esp, _stack_top
    mov ebp, esp

    call gdt_init

    push [multiboot_info]
    push [multiboot_magic]
    call kmain

    add esp, 8

    halt:
    hlt
    jmp halt

VMEM_BOTTOM equ 0xB8000
VMEM_TOP equ VMEM_BOTTOM+(80*25*2)



section .data
multiboot_info:
    dd 0
multiboot_magic:
    dd 0