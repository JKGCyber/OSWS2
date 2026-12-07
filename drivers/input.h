#ifndef INCLUDE_INPUT_H
#define INCLUDE_INPUT_H

#include "types.h"

#define INPUT_BUFFER_SIZE 256

void input_put_char(u8int c);                   /* keyboard handler adds a key */
u8int getc(void);                               /* take one key out */
u32int readline(char *buffer, u32int size);     /* read until enter */

#endif /* INCLUDE_INPUT_H */