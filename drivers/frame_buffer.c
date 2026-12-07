#include "io.h"
#include "frame_buffer.h"

/* cursor I/O ports and commands (book chapter 4) */
#define FB_COMMAND_PORT      0x3D4
#define FB_DATA_PORT         0x3D5
#define FB_HIGH_BYTE_COMMAND 14
#define FB_LOW_BYTE_COMMAND  15

char *fb = (char *) 0x000B8000;   /* framebuffer memory */

unsigned short cursor_x = 0;
unsigned short cursor_y = 0;
unsigned char current_fg = FB_LIGHT_GREY;
unsigned char current_bg = FB_BLACK;

/* book: byte 1 = character, byte 2 = colours */
void fb_write_cell(unsigned int i, char c, unsigned char fg, unsigned char bg)
{
    fb[i * 2] = c;
    fb[i * 2 + 1] = ((bg & 0x0F) << 4) | (fg & 0x0F);
}

/* book: send the 16-bit position as two 8-bit halves */
void fb_move_cursor(unsigned short pos)
{
    outb(FB_COMMAND_PORT, FB_HIGH_BYTE_COMMAND);
    outb(FB_DATA_PORT, ((pos >> 8) & 0x00FF));
    outb(FB_COMMAND_PORT, FB_LOW_BYTE_COMMAND);
    outb(FB_DATA_PORT, pos & 0x00FF);
}

/* 2D move: row y starts at cell y * 80 */
void fb_move(unsigned short x, unsigned short y)
{
    cursor_x = x;
    cursor_y = y;
    fb_move_cursor(y * FB_WIDTH + x);
}

void fb_set_colour(unsigned char fg, unsigned char bg)
{
    current_fg = fg;
    current_bg = bg;
}

/* fill every cell with a space, go to top left */
void fb_clear(void)
{
    unsigned int i;
    for (i = 0; i < FB_WIDTH * FB_HEIGHT; i++) {
        fb_write_cell(i, ' ', current_fg, current_bg);
    }
    fb_move(0, 0);
}

void fb_write_char(char c)
{
    if (c == '\n') {              /* new line */
        cursor_x = 0;
        cursor_y++;
    } else {
        fb_write_cell(cursor_y * FB_WIDTH + cursor_x, c, current_fg, current_bg);
        cursor_x++;
    }
    if (cursor_x >= FB_WIDTH) {   /* end of line: wrap */
        cursor_x = 0;
        cursor_y++;
    }
    if (cursor_y >= FB_HEIGHT) {  /* bottom: back to top */
        cursor_y = 0;
    }
    fb_move(cursor_x, cursor_y);
}

/* print until the '\0' at the end */
void fb_write_string(char *str)
{
    int i = 0;
    while (str[i] != '\0') {
        fb_write_char(str[i]);
        i++;
    }
}

/* % 10 gives the last digit, so store digits then print backwards */
void fb_write_number(int n)
{
    char digits[12];
    int count = 0;

    if (n == 0) {
        fb_write_char('0');
        return;
    }
    if (n < 0) {
        fb_write_char('-');
        n = -n;
    }
    while (n > 0) {
        digits[count] = '0' + (n % 10);
        n = n / 10;
        count++;
    }
    while (count > 0) {
        count--;
        fb_write_char(digits[count]);
    }
}

/* go back one cell and blank it */
void fb_backspace(void)
{
    if (cursor_x == 0 && cursor_y == 0) {
        return;                 /* nothing to delete */
    }
    if (cursor_x == 0) {        /* go to the end of the line above */
        cursor_x = FB_WIDTH - 1;
        cursor_y--;
    } else {
        cursor_x--;
    }
    fb_write_cell(cursor_y * FB_WIDTH + cursor_x, ' ', current_fg, current_bg);
    fb_move(cursor_x, cursor_y);
}