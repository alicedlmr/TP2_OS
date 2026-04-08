CC = gcc
CFLAGS = -Wall

default: biceps

biceps: biceps.o creme.o
	$(CC) $(CFLAGS) -o biceps biceps.o creme.o

biceps.o: biceps.c creme.h
	$(CC) $(CFLAGS) -c biceps.c

creme.o: creme.c creme.h
	$(CC) $(CFLAGS) -c creme.c

trace: CFLAGS += -DTRACE
trace: clean biceps


servudp: servudp.c
	$(CC) $(CFLAGS) -o servudp servudp.c

cliudp: cliudp.c
	$(CC) $(CFLAGS) -o cliudp cliudp.c

clean:
	rm -f *.o biceps servudp cliudp