CC = arm-none-eabi-gcc

CFLAGS = -mcpu=cortex-m3 -mthumb -O2 -g \
         -ffreestanding -fno-builtin -nostdlib \
         -fstack-usage
all:
	$(CC) $(CFLAGS) -T linker.ld \
	startup.s main.c -Wl,-Map=energy.map \
	-Wl,--build-id=none -lgcc -o energy.elf

clean:
	rm -f energy.elf energy.map
