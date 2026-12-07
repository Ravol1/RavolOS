section .text

global load_tr
global load_gdt
extern _stack_top

; Load the Task Register with a TSS descriptor selector.
; Input: selector passed on the stack.
load_tr:
    push ebp
    mov ebp, esp
    mov eax, [ebp + 8]

    ; Load TSS selector into TR.
    ltr eax

    pop ebp
    ret


; Load a GDT pointer and switch the CPU to the kernel data segments.
; Input: pointer to the GDTR structure passed on the stack.
load_gdt:
    push ebp
    mov ebp, esp

    ; Load the new GDT from the given address.
    mov eax, [ebp + 8]
    lgdt [eax]

    ; Reload segment registers to match the kernel data segment selector.
    ; 0x10 is the data segment descriptor index in the GDT.
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    ; Far jump to reload CS with the code segment selector (0x08).
    jmp 0x08:.reload_cs


; Resume execution after the code-segment reload.
.reload_cs:
    pop ebp
    ret

