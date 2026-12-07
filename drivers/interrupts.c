#include "interrupts.h"
#include "pic.h"
#include "io.h"
#include "frame_buffer.h"
#include "keyboard.h"
#include "input.h"

#define INTERRUPTS_DESCRIPTOR_COUNT 256
#define INTERRUPTS_KEYBOARD 33
#define INPUT_BUFFER_SIZE 256

struct IDTDescriptor idt_descriptors[INTERRUPTS_DESCRIPTOR_COUNT];
struct IDT idt;

u32int BUFFER_COUNT;

void interrupts_init_descriptor(s32int index, u32int address)
{
    idt_descriptors[index].offset_high = (address >> 16) & 0xFFFF;  // offset bits 16..31
    idt_descriptors[index].offset_low = (address & 0xFFFF);         // offset bits 0..15

    idt_descriptors[index].segment_selector = 0x08;  // the code segment in GRUB's GDT
    idt_descriptors[index].reserved = 0x00;          // Reserved.

    /* P = 1 (present), DPL = 0 (kernel), S = 0, 0xE = 32-bit interrupt gate */
    idt_descriptors[index].type_and_attr = (0x01 << 7) |   // P
                                           (0x00 << 6) | (0x00 << 5) |  // DPL
                                           0xe;            // 32-bit interrupt gate
}

void interrupts_install_idt()
{
    interrupts_init_descriptor(INTERRUPTS_KEYBOARD, (u32int) interrupt_handler_33);

    idt.address = (s32int) &idt_descriptors;
    idt.size = sizeof(struct IDTDescriptor) * INTERRUPTS_DESCRIPTOR_COUNT;
    load_idt((s32int) &idt);

    pic_remap(PIC_1_OFFSET, PIC_2_OFFSET);

    // Unmask keyboard interrupt (IRQ1)
    outb(0x21, inb(0x21) & ~(1 << 1));
}


void interrupt_handler(__attribute__((unused)) struct cpu_state cpu, u32int interrupt,
                       __attribute__((unused)) struct stack_state stack)
{
    u8int input;
    u8int ascii;

    switch (interrupt) {
    case INTERRUPTS_KEYBOARD:
        while ((inb(0x64) & 1)) {
            input = keyboard_read_scan_code();
            // Only process if it's not a break code
            if (!(input & 0x80)) {
                if (input <= KEYBOARD_MAX_ASCII) {
                    ascii = keyboard_scan_code_to_ascii(input);
                    if (ascii != 0) {
                        input_put_char(ascii);
                    }
                }
            }
        }
        pic_acknowledge(interrupt);
        break;

    default:
        break;
    }
}