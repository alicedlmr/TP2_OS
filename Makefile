CC = gcc
CFLAGS = -Wall -Werror -pthread

default: biceps

# -lreadline est nécessaire pour utiliser la bibliothèque readline qui gère l'historique et l'édition de ligne dans biceps
biceps: biceps.o creme.o gescom.o
	$(CC) $(CFLAGS) -o biceps biceps.o creme.o gescom.o -lreadline

biceps.o: biceps.c creme.h gescom.h
	$(CC) $(CFLAGS) -c biceps.c

creme.o: creme.c creme.h
	$(CC) $(CFLAGS) -c creme.c

gescom.o: gescom.c gescom.h
	$(CC) $(CFLAGS) -c gescom.c

trace: CFLAGS += -DTRACE
trace: clean biceps

servudp: servudp.c
	$(CC) $(CFLAGS) -o servudp servudp.c

cliudp: cliudp.c
	$(CC) $(CFLAGS) -o cliudp cliudp.c

memory-leak: CFLAGS = -g -O0 -Wall -Werror -pthread
memory-leak: clean
	$(CC) $(CFLAGS) -c biceps.c
	$(CC) $(CFLAGS) -c creme.c
	$(CC) $(CFLAGS) -c gescom.c
	$(CC) $(CFLAGS) -o biceps biceps.o creme.o gescom.o -lreadline -pthread

clean:
	rm -f *.o biceps servudp cliudp

.PHONY: default clean trace memory-leak