CC=gcc

#Default values for framesize and varmemsize if not provided
framesize ?= 30
varmemsize ?= 100

# Add -D options to CFLAGS
CFLAGS += -D FRAMESIZE=$(framesize) -D VARMEMSIZE=$(varmemsize)

mysh: shell.c interpreter.c shellmemory.c
	$(CC) $(CFLAGS) -c shell.c interpreter.c shellmemory.c scheduler.c pcb.c queue.c
	$(CC) $(CFLAGS) -o mysh shell.o interpreter.o shellmemory.o scheduler.o pcb.o queue.o

clean: 
	rm mysh; rm *.o
