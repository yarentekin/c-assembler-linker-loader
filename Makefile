CC=gcc
CFLAGS=-std=c11 -O2 -Wall -Wextra

all: assembler linker loader

common.o: common.c common.h
	$(CC) $(CFLAGS) -c common.c

assembler: assembler.c common.o common.h
	$(CC) $(CFLAGS) assembler.c common.o -o assembler

linker: linker.c common.o common.h
	$(CC) $(CFLAGS) linker.c common.o -o linker

loader: loader.c common.o common.h
	$(CC) $(CFLAGS) loader.c common.o -o loader

clean:
	rm -f *.o assembler linker loader
