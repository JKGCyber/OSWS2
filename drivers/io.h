#ifndef INCLUDE_IO_H
#define INCLUDE_IO_H

/* send data to an I/O port, defined in io.s */
void outb(unsigned short port, unsigned char data);

unsigned char inb(unsigned short port);

#endif