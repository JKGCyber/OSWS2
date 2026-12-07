#ifndef INCLUDE_FRAME_BUFFER_H
#define INCLUDE_FRAME_BUFFER_H

#define FB_WIDTH  80      /* 80 columns */
#define FB_HEIGHT 25      /* 25 rows */

/* some of the 16 colours */
#define FB_BLACK       0
#define FB_BLUE        1
#define FB_GREEN       2
#define FB_RED         4
#define FB_LIGHT_GREY  7
#define FB_YELLOW      14
#define FB_WHITE       15

void fb_write_cell(unsigned int i, char c, unsigned char fg, unsigned char bg);
void fb_move_cursor(unsigned short pos);
void fb_move(unsigned short x, unsigned short y);
void fb_set_colour(unsigned char fg, unsigned char bg);
void fb_clear(void);
void fb_write_char(char c);
void fb_write_string(char *str);
void fb_write_number(int n);
void fb_backspace(void);

#endif