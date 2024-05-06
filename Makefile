CC = gcc
CFLAGS = -g3
SPREFIX = source/
TPREFIX = tests/
SCRIPT = scrpits/

.PHONY: all
all: oss.o my_timer.o user_process.o process_table.o resources.o
	$(CC) $(CFLAGS) -o oss oss.o my_timer.o process_table.o
	$(CC) $(CFLAGS) -o user_process user_process.o my_timer.o

oss.o: $(SPREFIX)oss.c $(SPREFIX)oss.h $(SPREFIX)process_table.h $(SPREFIX)my_timer.h
	$(CC) $(CFLAGS) -c $(SPREFIX)oss.c

user_process.o: $(SPREFIX)user_process.c $(SPREFIX)user_process.h $(SPREFIX)my_timer.h
	$(CC) $(CFLAGS) -c $(SPREFIX)user_process.c

log_messages.o: $(SPREFIX)log_messages8i.c $(SPREFIX)log_messages.h
	$(CC) $(CFLAGS) -c $(SPREFIX)log_messages.c

process_table.o: $(SPREFIX)process_table.c $(SPREFIX)process_table.h 
	$(CC) $(CFLAGS) -c $(SPREFIX)process_table.c

my_timer.o: $(SPREFIX)my_timer.c $(SPREFIX)my_timer.h
	$(CC) $(CFLAGS) -c $(SPREFIX)my_timer.c

resources.o: $(SPREFIX)resources.c $(SPREFIX)resources.h
	$(CC) $(CFLAGS) -c $(SPREFIX)resources.c

test_up.o: $(TPREFIX)test_up.c $(SPREFIX)user_process.c $(SPREFIX)user_process.h
	$(CC) $(CFLAGS) -c $(TPREFIX)test_up.c

test_up: test_up.o
	$(CC) $(CFLAGS) -o test_up test_up.o

.PHONY: clean
clean:
	/bin/rm -f *.o oss user_process