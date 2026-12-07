global loader                   ; the entry symbol for ELF

extern sum_of_three             
extern multiply
extern max_of_two
extern kmain

MAGIC_NUMBER equ 0x1BADB002     ; define the magic number constant
FLAGS        equ 0x0            ; multiboot flags
CHECKSUM     equ -MAGIC_NUMBER  ; calculate the checksum
                                ; (magic number + checksum + flags should equal 0)

KERNEL_STACK_SIZE equ 4096      ; size of stack in bytes

section .bss
align 4                         ; align at 4 bytes
kernel_stack:                   ; label points to beginning of memory
    resb KERNEL_STACK_SIZE      ; reserve stack for the kernel

section .text                   ; start of the text (code) section
align 4                         ; the code must be 4 byte aligned
    dd MAGIC_NUMBER             ; write the magic number to the machine code,
    dd FLAGS                    ; the flags,
    dd CHECKSUM                 ; and the checksum

loader:                         ; the loader label (defined as entry point in linker script)
    mov eax, 0xCAFEBABE         ; place the number 0xCAFEBABE in the register eax
    mov esp, kernel_stack + KERNEL_STACK_SIZE   ; point esp to the top of the stack



    push dword 4            ; multiply(3, 4)
    push dword 3
    call multiply           ; answer 12 comes back in eax
    mov ebx, eax            ; keep it in ebx

    push dword 9            ; max_of_two(7, 9)
    push dword 7
    call max_of_two         ; answer 9 comes back in eax
    mov ecx, eax            ; keep it in ecx

    push dword 3            ; sum_of_three(1, 2, 3), as in the book
    push dword 2
    push dword 1
    call sum_of_three       ; answer 6 stays in eax
    
    call kmain
    
.loop:
    jmp .loop                   ; loop forever
