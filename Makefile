CC = gcc
CFLAGS = -g3

all:	shared_mem.o clock.o user.o oss.o
	$(CC) $(CFLAGS) -o oss oss.o clock.o shared_mem.o
	$(CC) $(CFLAGS) -o user user.o clock.o shared_mem.o

oss:	oss.o shared_mem.o clock.o
	$(CC) $(CFLAGS) -o oss oss.o clock.o shared_mem.o

user:	user.o shared_mem.o clock.o
	$(CC) $(CFLAGS) -o user user.o clock.o shared_mem.o

user.o:	user.c user.h clock.h shared_mem.h
	$(CC) $(CFLAGS) -c user.c 

oss.o:	oss.c oss.h clock.h shared_mem.h
	$(CC) $(CFLAGS) -c oss.c 

clock.o:	clock.c clock.h
	$(CC) $(CFLAGS) -c clock.c

shared_mem.o:	shared_mem.c shared_mem.h
	$(CC) $(CFLAGS) -c shared_mem.c

.PHONY: clean clean_all
clean: 
	/bin/rm -f *.o user oss

clean_all: 
	/bin/rm -f *.o *.txt a.out user oss