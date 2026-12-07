#include "../drivers/frame_buffer.h"

/* your Task 2 functions, from functions.c */
int sum_of_three(int arg1, int arg2, int arg3);
int multiply(int a, int b);

void kmain(void)
{
    fb_set_colour(FB_WHITE, FB_BLACK);
    fb_clear();

    fb_set_colour(FB_YELLOW, FB_BLUE);  
    fb_write_string("Tiny OS - Worksheet 2 Part 1");
    fb_set_colour(FB_WHITE, FB_BLACK);
    fb_write_string("\n\n");

    fb_write_string("sum_of_three(1, 2, 3) = ");
    fb_write_number(sum_of_three(1, 2, 3));
    fb_write_string("\nmultiply(3, 4) = ");
    fb_write_number(multiply(3, 4));

    fb_move(40, 12);
    fb_write_string("I am at x=40, y=12");

    interrupts_install_idt();       
    enable_hardware_interrupts();   
}