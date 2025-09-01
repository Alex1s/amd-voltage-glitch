CC = gcc
CFLAGS = -g -mavx512f -Wall -Wextra -Werror -Wpedantic -fcf-protection=none
LDFLAGS = -static
OBJDUMP = objdump
OBJDUMP_FLAGS = -d -M intel -j .text

.PHONY: all clean

all: counter counter.lss loader loader.lss

counter: counter.c
	$(CC) $(CFLAGS) $(LDFLAGS) -o counter counter.c

counter.lss: counter
	$(OBJDUMP) $(OBJDUMP_FLAGS) --disassemble=action_asm_naked counter > counter.lss

loader: loader.c
	$(CC) $(CFLAGS) $(LDFLAGS) -o loader loader.c

loader.lss: loader
	$(OBJDUMP) $(OBJDUMP_FLAGS) --disassemble=action_asm_naked loader > loader.lss

clean:
	rm -f counter
	rm -f counter.lss
	rm -f loader
	rm -f loader.lss
