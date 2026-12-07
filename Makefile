all: os.iso

source/loader.o: source/loader.asm
	nasm -f elf source/loader.asm

source/functions.o: source/functions.c
	gcc -m32 -nostdlib -nostdinc -fno-builtin -fno-stack-protector -nostartfiles -nodefaultlibs -Wall -Wextra -Werror -c source/functions.c -o source/functions.o

source/kmain.o: source/kmain.c
	gcc -m32 -nostdlib -nostdinc -fno-builtin -fno-stack-protector -nostartfiles -nodefaultlibs -Wall -Wextra -Werror -c source/kmain.c -o source/kmain.o

drivers/frame_buffer.o: drivers/frame_buffer.c
	gcc -m32 -nostdlib -nostdinc -fno-builtin -fno-stack-protector -nostartfiles -nodefaultlibs -Wall -Wextra -Werror -c drivers/frame_buffer.c -o drivers/frame_buffer.o

drivers/io.o: drivers/io.s
	nasm -f elf drivers/io.s -o drivers/io.o

kernel.elf: source/loader.o source/functions.o source/kmain.o drivers/frame_buffer.o drivers/io.o
	ld -T source/link.ld -melf_i386 source/loader.o source/functions.o source/kmain.o drivers/frame_buffer.o drivers/io.o -o kernel.elf

os.iso: kernel.elf
	cp kernel.elf iso/boot/
	genisoimage -R -b boot/grub/stage2_eltorito -no-emul-boot -boot-load-size 4 -A os -input-charset utf8 -quiet -boot-info-table -o os.iso iso

run: os.iso
	qemu-system-i386 -display curses -monitor telnet::45454,server,nowait -serial mon:stdio -boot d -cdrom os.iso -m 32 -d cpu -D logQ.txt