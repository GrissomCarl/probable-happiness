CC = gcc
CFLAGS = -g3
SPREFIX = source/
TPREFIX = tests/
SCRIPT = scrpits/

.PHONY: all
all: oss.o my_timer.o user_process.o process_table.o 
	$(CC) $(CFLAGS) -o oss oss.o my_timer.o process_table.o
	$(CC) $(CFLAGS) -o user_process user_process.o my_timer.o

oss.o: $(SPREFIX)oss.c $(SPREFIX)oss.h $(SPREFIX)process_table.h $(SPREFIX)my_timer.h
	$(CC) $(CFLAGS) -c $(SPREFIX)oss.c

user_process.o: $(SPREFIX)user_process.c $(SPREFIX)user_process.h $(SPREFIX)my_timer.h
	$(CC) $(CFLAGS) -c $(SPREFIX)user_process.c

process_table.o: $(SPREFIX)process_table.c $(SPREFIX)process_table.h 
	$(CC) $(CFLAGS) -c $(SPREFIX)process_table.c

my_timer.o: $(SPREFIX)my_timer.c $(SPREFIX)my_timer.h
	$(CC) $(CFLAGS) -c $(SPREFIX)my_timer.c

test_up.o: $(TPREFIX)test_up.c $(SPREFIX)user_process.c $(SPREFIX)user_process.h
	$(CC) $(CFLAGS) -c $(TPREFIX)test_up.c

test_up: test_up.o
	$(CC) $(CFLAGS) -o test_up test_up.o

.PHONY: clean
clean:
	/bin/rm -f *.o *_log oss user_process