# OSWS2

This repository has both parts of work sheet 2. Part 1 is booting a tiny OS, calling C from assembly and writing to the screen. Part 2 is keyboard input with interrupts.

## Full Repository and Break Down
    OSWS2
    Makefile
    iso/boot/grub
        menu.lst
    source
        loader.asm
        link.ld
        functions.c
        functions.h
        kmain.c
    drivers
        io.s
        io.h
        frame_buffer.c
        frame_buffer.h
        types.h
        pic.c
        pic.h
        interrupts.c
        interrupts.h
        interrupt_asm.s
        interrupt_handlers.s
        hardware_interrupt_enabler.s
        hardware_interrupt_enabler.h
        keyboard.c
        keyboard.h
        input.c
        input.h

## Part 1 Breakdown
    OSWS2
    Makefile
    iso/boot/grub
        menu.lst
    source
        loader.asm
        link.ld
        functions.c
        functions.h
        kmain.c
    drivers
        io.s
        io.h
        frame_buffer.c
        frame_buffer.h

## Part 2 Breakdown
    OSWS2
    drivers
        types.h
        pic.c
        pic.h
        interrupts.c
        interrupts.h
        interrupt_asm.s
        interrupt_handlers.s
        hardware_interrupt_enabler.s
        hardware_interrupt_enabler.h
        keyboard.c
        keyboard.h
        input.c
        input.h


## Worksheet 2 Part 1

### Task 1
Created source/loader.asm following chapter 2 of the book where GRUB treats it as a kernel because it starts with this number (0x1BADB002) and also comes with two more values flags and checksum 
The code just puts 0xCAFEBABE into eax and loops forever link.ld tells ld to load the kernel at 1 MB
I put stage2_eltorito and menu.lst in iso/boot/grub, made the ISO with genisoimage and booted it in QEMU.


global loader                   ; the entry point, so the linker can see it

MAGIC_NUMBER equ 0x1BADB002     ; GRUB looks for this number
FLAGS        equ 0x0            ; no extra options
CHECKSUM     equ -MAGIC_NUMBER  ; magic + flags + checksum must add up to 0

section .text
align 4                         ; the header must be on a 4-byte boundary
    dd MAGIC_NUMBER             ; write the 3 header values into the file
    dd FLAGS
    dd CHECKSUM

loader:
    mov eax, 0xCAFEBABE         ; put a number we can find in the log
.loop:
    jmp .loop                   ; loop forever (there is nothing to return to)

dd writes a 4-byte value straight into the program. These 3 values are the multiboot header. 
GRUB searches the start of the file for them.
Checksum: GRUB adds magic + flags + checksum and checks it is 0. That way it knows the header is real and not random bytes.
jmp .loop: there is no other program to go back to, so the kernel must never "finish".

ENTRY(loader)                /* start running at the label loader */
SECTIONS {
    . = 0x00100000;          /* load the kernel at 1 MB */
    .text ALIGN (0x1000) : { *(.text) }
    ...
}
Why 1 MB: memory below 1 MB is used by the BIOS and GRUB, so the book loads the kernel above it.

#### Makefile

os.iso  needs  kernel.elf  needs  source/loader.o  needs  source/loader.asm

#### Testing 
I booted it in QEMU, stopped it, and searched the log:

grep EAX logQ.txt
EAX=cafebabe ...

![Task 1 working](image.png)

### Task 2 
To start with I had to made a stack in the loader, because C functions need one for arguments, local variables and return addresses.
Wrote the 3 functions with sum_of_three from the book, my own multiply and max_of_two
Called each function from the loader and kept each answer in a different register.

Stack Code:

KERNEL_STACK_SIZE equ 4096          ; 4 KB stack

section .bss
align 4                             ; start on an address divisible by 4
kernel_stack:                       ; label = the START of the reserved memory
    resb KERNEL_STACK_SIZE          ; reserve 4096 empty bytes

; in loader:
    mov esp, kernel_stack + KERNEL_STACK_SIZE

section .bss is for memory that starts empty. resb reserves bytes without storing them in the file.
esp is the stack pointer. On x86 the stack grows downwards: every push makes esp smaller. So esp has to start at the end of the memory (start + 4096), not the start.
align 4: the CPU reads 4-byte values fastest from addresses divisible by 4.



extern sum_of_three             ; these live in functions.c
extern multiply
extern max_of_two

    push dword 4                ; multiply(3, 4)
    push dword 3
    call multiply               ; answer comes back in eax
    mov ebx, eax                ; keep it safe in ebx

    push dword 9                ; max_of_two(7, 9)
    push dword 7
    call max_of_two
    mov ecx, eax                ; keep it in ecx

    push dword 3                ; sum_of_three(1, 2, 3), the book's example
    push dword 2
    push dword 1
    call sum_of_three           ; answer stays in eax


C reads the first argument from the top of the stack, and the last thing pushed is on top. So the first argument is pushed last.
call pushes the return address and jumps into the function. When C does return, the CPU comes back to the next line.
With the answer returing in EAX

I added mov ebx, eax and mov ecx, eax because each call overwrites EAX, and I wanted to see all 3 answers in the log.


All three answers are right, so the stack works, the arguments reach the C functions and the answers come back in EAX. If the stack was set up wrong, the call would crash the kernel and nothing would be in the log.
EAX=00000006   sum_of_three(1, 2, 3) = 6
EBX=0000000c   multiply(3, 4) = 12   (0xc in hex)
ECX=00000009   max_of_two(7, 9) = 9


![Task 2 working](image-1.png)


### Task 3
I had to write drivers so my kernel can print text in colour, with a cursor that moves, using the framebuffer and I/O ports
Also updated my Makefile explicit rules for each new file, and run changed to curses + telnet so I can see the screen.

global outb
; stack: [esp + 8] the data byte
;        [esp + 4] the port
;        [esp    ] return address
outb:
    mov al, [esp + 8]       ; the byte to send
    mov dx, [esp + 4]       ; the port number
    out dx, al              ; send it
    ret

C has no instruction for ports, so this is in assembly. C calls it like a normal function: outb(port, data). Because of cdecl, the first argument (port) is at [esp + 4], just above the return address

![task3 working](image-2.png)




## Worksheet 2 Part 2
### Task 1
 Keyboard interrupts Aim
Stop the CPU from having to keep checking the keyboard. Instead the keyboard interrupts the CPU, and my handler reads the key.

types.h: short names like u8int (1 byte) and u32int (4 bytes).
io.s / io.h: added inb to read a byte from a port.

interrupts.h, interrupts.c, interrupt_asm.s, interrupt_handlers.s, hardware_interrupt_enabler.s/.h, keyboard.c/.h

fb_backspace added to the framebuffer.
kmain.c: calls interrupts_install_idt() then enable_hardware_interrupts()


inb:
    mov dx, [esp + 4]       ; the port number
    in  al, dx              ; read one byte from the port
    ret                     ; C gets the return value from al/eax


    remapping the PIC (pic.c)
void pic_remap(s32int offset1, s32int offset2)
{
    outb(PIC_1_COMMAND, PIC_ICW1_INIT | PIC_ICW1_ICW4);  /* ICW1: start setup */
    outb(PIC_2_COMMAND, PIC_ICW1_INIT | PIC_ICW1_ICW4);
    outb(PIC_1_DATA, offset1);   /* ICW2: master's IRQs start at 32 */
    outb(PIC_2_DATA, offset2);   /*       slave's start at 40      */
    outb(PIC_1_DATA, 4);         /* ICW3: slave is on master's IRQ 2 (bit 2 = 4) */
    outb(PIC_2_DATA, 2);         /*       slave's id is 2 */
    outb(PIC_1_DATA, PIC_ICW4_8086);  /* ICW4: 8086 mode */
    outb(PIC_2_DATA, PIC_ICW4_8086);
    outb(PIC_1_DATA, 0xFD);      /* mask: only IRQ 1 (keyboard) on */
    outb(PIC_2_DATA, 0xFF);      /* everything on the slave off */
}
Why remap: by default the PIC uses interrupt numbers that clash with the CPU's own error numbers (0 to 31). Moving them to 32 to 47 means the keyboard (IRQ 1) becomes 32 + 1 = 33.
ICW1 to ICW4 are the 4 setup messages the PIC expects, in this order.
Mask 0xFD = 1111 1101: a 1 turns an IRQ off. Only bit 1 (keyboard) is 0. I only have an IDT entry for 33, so if the timer (IRQ 0) was on, it would arrive with no handler and crash the OS.



 the assembly handler (interrupt_asm.s)
%macro no_error_code_interrupt_handler 1
global interrupt_handler_%1
interrupt_handler_%1:
    push dword 0                    ; fake error code, so the stack always looks the same
    push dword %1                   ; the interrupt number
    jmp  common_interrupt_handler
%endmacro

common_interrupt_handler:
    push eax ... push edi           ; save the registers
    call interrupt_handler          ; the C function
    pop  edi ... pop  eax           ; restore them (opposite order)
    add  esp, 8                     ; remove the error code + number
    iret                            ; go back to the interrupted code

no_error_code_interrupt_handler 33  ; the keyboard
A macro is a template: no_error_code_interrupt_handler 33 writes out a handler called interrupt_handler_33.
Saving the registers matters because the interrupt can happen in the middle of any code. That code must get its registers back exactly as they were.
iret (not ret) because the CPU pushed extra things (flags and the code segment) when the interrupt started.


C handler (interrupts.c)
case INTERRUPTS_KEYBOARD:                        /* 33 */
    while ((inb(0x64) & 1)) {                    /* while a key is waiting */
        input = keyboard_read_scan_code();       /* inb(0x60) */
        if (!(input & 0x80)) {                   /* press, not release */
            ascii = keyboard_scan_code_to_ascii(input);
            if (ascii != 0) {
                input_put_char(ascii);           /* Task 2: into the buffer */
            }
        }
    }
    pic_acknowledge(interrupt);
    break;
The keyboard sends a scan code (which key), not a letter. keyboard_scan_code_to_ascii is a big switch, for example 0x1E is 'a'.
Releasing a key sends the same code with bit 7 set (0x80), so I ignore those, otherwise every letter would appear twice.


### Task 2
    The keyboard handler calls input_put_char instead of printing the key.

    the circular buffer
u8int input_buffer[INPUT_BUFFER_SIZE];
volatile u32int write_index = 0;    /* where the next key goes      */
volatile u32int read_index = 0;     /* where the next key is read   */
volatile u32int buffer_count = 0;   /* how many keys are waiting    */

void input_put_char(u8int c)
{
    if (buffer_count == INPUT_BUFFER_SIZE) {
        return;                                     /* full: drop the key */
    }
    input_buffer[write_index] = c;
    write_index = (write_index + 1) % INPUT_BUFFER_SIZE;   /* wrap to 0 at the end */
    buffer_count++;


    % INPUT_BUFFER_SIZE makes the index go back to 0 at the end, so the same array is reused forever.


     getc
u8int getc(void)
{
    u8int c;
    while (buffer_count == 0) {
    }                                   /* wait for a key (busy-wait) */

    disable_hardware_interrupts();      /* cli */
    c = input_buffer[read_index];
    read_index = (read_index + 1) % INPUT_BUFFER_SIZE;
    buffer_count--;
    enable_hardware_interrupts();       /* sti */
    return c;
}
Busy-wait: loop until the interrupt has put a key in.

buffer_count-- and the handler's buffer_count++ must not happen at the same time, or the count could go wrong
Turning interrupts off for those 3 lines stops that. A key pressed then isn't lost: the PIC waits and delivers it after sti

readline
if (c == '\n') {                        /* Enter: the line is done */
    fb_newline();
    break;
} else if (c == '\b') {                 /* Backspace */
    if (length > 0) {                   /* only inside this line */
        length--;
        fb_backspace();
    }
} else if (length < size - 1) {        /* normal key, if there's room */
    buffer[length] = c;
    length++;
    fb_write_char(c);                   /* echo it */
}
...
buffer[length] = '\0';                  /* end the string */
return length;

Echo: readline prints each key, so the user sees what they type.
Backspace only works while length > 0, so it can't delete the prompt or earlier text on screen.


### Problems I Faced
Copying from the PDF dropped spaces, dashes and the final }, so I retyped the commands
section .text: didn't work properly. The sheet has a colon after .text, which becomes part of the section name, so I wrote section .text without it.
The sheet's commands assume you are inside source/, but I ran them from ~/OSWS2, so I put source/ in front of the file paths.
The colours on screen were wrong. The book puts the foreground and background the wrong way round in the colour byte, so I fixed it with (bg << 4) | fg.
type.h and types.h were mixed up. The sheet's includes use both names, so I named my file types.h and changed every include to match.
interrupts.c didn't know the keyboard and input functions. When I first built Part 2, gcc said keyboard_read_scan_code, KEYBOARD_MAX_ASCII and input_put_char were undeclared, so I added #include "keyboard.h" and #include "input.h" to interrupts.c
QEMU wouldn't quit with Ctrl+A X. The curses window takes the key presses, so I quit through the telnet monitor instead.