CC = gcc
CFLAGS = -g3

all:	shared_mem.o clock.o user.o oss.o process_table.o random_num.o main.o
	$(CC) $(CFLAGS) -o oss main.o oss.o clock.o shared_mem.o process_table.o random_num.o
	$(CC) $(CFLAGS) -o user user.o clock.o shared_mem.o random_num.o

oss:	oss.o shared_mem.o clock.o process_table.o
	$(CC) $(CFLAGS) -o oss oss.o clock.o shared_mem.o process_table.o

user:	user.o shared_mem.o clock.o random_num.o
	$(CC) $(CFLAGS) -o user user.o clock.o shared_mem.o random_num.o

main.o: main.c main.h oss.h random_num.h
	$(CC) $(CFLAGS) -c main.c

user.o:	user.c user.h clock.h shared_mem.h random_num.h
	$(CC) $(CFLAGS) -c user.c 

oss.o:	oss.c oss.h clock.h shared_mem.h random_num.h process_table.h
	$(CC) $(CFLAGS) -c oss.c 

process_table.o: process_table.c process_table.h clock.h
	$(CC) $(CFLAGS) -c process_table.c

clock.o:	clock.c clock.h
	$(CC) $(CFLAGS) -c clock.c

shared_mem.o:	shared_mem.c shared_mem.h
	$(CC) $(CFLAGS) -c shared_mem.c

random_num.o: random_num.c random_num.h
	$(CC) $(CFLAGS) -c random_num.c

.PHONY: clean
clean: 
	/bin/rm -f *.o user oss
