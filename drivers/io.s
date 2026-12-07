global outb                 ; make outb visible to C

; outb - send a byte to an I/O port (book chapter 4)
; [esp + 8] the data byte
; [esp + 4] the I/O port
; [esp    ] return address
outb:
    mov al, [esp + 8]       ; data to send
    mov dx, [esp + 4]       ; port number
    out dx, al              ; send it
    ret