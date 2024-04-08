CC = gcc
CFLAGS = -g3


all: oss.o user_process.o my_timer.o
	$(CC) $(CFLAGS) -o oss oss.o my_timer.o
	$(CC) $(CFLAGS) -o user_process user_process.o my_timer.o

oss.o: source/oss.c source/oss.h
	$(CC) $(CFLAGS) -c source/oss.c 

user_process.o: source/user_process.c source/user_process.h
	$(CC) $(CFLAGS) -c source/user_process.c 

my_timer.o: source/my_timer.c source/my_timer.h
	$(CC) $(CFLAGS) -c source/my_timer.c

clean: 
	/bin/rm -f *.o oss user_process
