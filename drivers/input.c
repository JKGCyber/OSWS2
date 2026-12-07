#include "input.h"
#include "frame_buffer.h"
#include "hardware_interrupt_enabler.h"

/* circular buffer: write at write_index, read at read_index,
   % makes the index wrap back to 0 at the end */
u8int input_buffer[INPUT_BUFFER_SIZE];
volatile u32int write_index = 0;
volatile u32int read_index = 0;
volatile u32int buffer_count = 0;

void input_put_char(u8int c)
{
    if (buffer_count == INPUT_BUFFER_SIZE) {    /* full: drop the key */
        return;
    }
    input_buffer[write_index] = c;
    write_index = (write_index + 1) % INPUT_BUFFER_SIZE;
    buffer_count++;
}

u8int getc(void)
{
    u8int c;

    while (buffer_count == 0) {                 /* empty: wait for a key */
    }

    disable_hardware_interrupts();              /* cli while we change it */
    c = input_buffer[read_index];
    read_index = (read_index + 1) % INPUT_BUFFER_SIZE;
    buffer_count--;
    enable_hardware_interrupts();               /* sti */

    return c;
}

u32int readline(char *buffer, u32int size)
{
    u32int length = 0;
    u8int c;

    if (size == 0) {
        return 0;
    }

    while (1) {
        c = getc();
        if (c == '\n') {                        /* enter: line done */
            fb_write_char('\n');
            break;
        } else if (c == '\b') {                 /* backspace */
            if (length > 0) {
                length--;
                fb_backspace();
            }
        } else if (length < size - 1) {         /* room left: store + show */
            buffer[length] = c;
            length++;
            fb_write_char(c);
        }                                       /* else full: ignore key */
    }

    buffer[length] = '\0';                      /* end the string */
    return length;
}