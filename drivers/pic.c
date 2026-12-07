#include "io.h"
#include "pic.h"

/* move the PIC's interrupts to 0x20-0x2F, because
   0-31 are used by the CPU for its own errors */
void pic_remap(s32int offset1, s32int offset2)
{
    /* ICW1: start setting up both PICs */
    outb(PIC_1_COMMAND, PIC_ICW1_INIT | PIC_ICW1_ICW4);
    outb(PIC_2_COMMAND, PIC_ICW1_INIT | PIC_ICW1_ICW4);

    /* ICW2: the new interrupt numbers */
    outb(PIC_1_DATA, offset1);
    outb(PIC_2_DATA, offset2);

    /* ICW3: the slave PIC is wired to IRQ 2 of the master */
    outb(PIC_1_DATA, 4);
    outb(PIC_2_DATA, 2);

    /* ICW4: 8086 mode */
    outb(PIC_1_DATA, PIC_ICW4_8086);
    outb(PIC_2_DATA, PIC_ICW4_8086);

    /* turn off every IRQ except the keyboard (IRQ 1).
       a 1 bit = off, so 0xFD = 1111 1101 */
    outb(PIC_1_DATA, 0xFD);
    outb(PIC_2_DATA, 0xFF);
}

/* tell the PIC we've finished, or it won't send any more interrupts */
void pic_acknowledge(u32int interrupt)
{
    if (interrupt < PIC_1_OFFSET || interrupt > PIC_2_END) {
        return;     /* not from the PIC */
    }

    if (interrupt < PIC_2_OFFSET) {
        outb(PIC_1_COMMAND_PORT, PIC_ACKNOWLEDGE);
    } else {
        outb(PIC_2_COMMAND_PORT, PIC_ACKNOWLEDGE);
        outb(PIC_1_COMMAND_PORT, PIC_ACKNOWLEDGE);
    }
}