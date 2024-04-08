CC = gcc
CFLAGS = -g3
FPREFIX = ../source/


timer_test: timer_test.o my_timer.o 
	$(CC) $(CFLAGS) -o timer_test timer_test.o my_timer.o

timer_test.o: timer_test.c $(FPREFIX)my_timer.h
	$(CC) $(CFLAGS) -c timer_test.c

oss.o: $(FPREFIX)oss.c $(FPREFIX)oss.h
	$(CC) $(CFLAGS) -c $(FPREFIX)oss.c 

user_process.o: $(FPREFIX)user_process.c $(FPREFIX)user_process.h
	$(CC) $(CFLAGS) -c $(FPREFIX)user_process.c 

my_timer.o: $(FPREFIX)my_timer.c $(FPREFIX)my_timer.h
	$(CC) $(CFLAGS) -c $(FPREFIX)my_timer.c

clean: 
	/bin/rm -f *.o *_test
