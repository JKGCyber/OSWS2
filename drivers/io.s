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


global inb                  ; make inb visible to C

; inb - returns a byte from the given I/O port
; stack: [esp + 4] the address of the I/O port
;        [esp    ] the return address
inb:
    mov dx, [esp + 4]       ; move the I/O port address into dx
    in al, dx               ; read a byte from the port into al
    ret                     ; return the byte (it's in al)