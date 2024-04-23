CC = gcc
CFLAGS = -g3
SPREFIX = source/
TPREFIX = tests/
SCRIPT = scrpits/

.PHONY: all
all: oss_main.o oss.o user_main.o my_timer.o user_process.o
	$(CC) $(CFLAGS) -o oss oss_main.o oss.o 
	$(CC) $(CFLAGS) -o user_process user_main.o user_process.o my_timer.o

oss_main.o: $(SPREFIX)oss_main.c $(SPREFIX)oss.h $(SPREFIX)shared.h $(SPREFIX)my_timer.h
	$(CC) $(CFLAGS) -c $(SPREFIX)oss_main.c

oss.o: $(SPREFIX)oss.c $(SPREFIX)oss.h
	$(CC) $(CFLAGS) -c $(SPREFIX)oss.c

user_main.o:	$(SPREFIX)user_main.c $(SPREFIX)user_process.h $(SPREFIX)shared.h $(SPREFIX)my_timer.h
	$(CC) $(CFLAGS) -c $(SPREFIX)user_main.c 

user_process.o: $(SPREFIX)user_process.c $(SPREFIX)user_process.h
	$(CC) $(CFLAGS) -c $(SPREFIX)user_process.c

my_timer.o: $(SPREFIX)my_timer.c $(SPREFIX)my_timer.h
	$(CC) $(CFLAGS) -c $(SPREFIX)my_timer.c

test_up.o: $(TPREFIX)test_up.c $(SPREFIX)user_process.c $(SPREFIX)user_process.h
	$(CC) $(CFLAGS) -c $(TPREFIX)test_up.c

test_up: test_up.o
	$(CC) $(CFLAGS) -o test_up test_up.o

.PHONY: clean
clean:
	/bin/rm -f *.o oss user_process