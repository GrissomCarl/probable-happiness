CC = gcc
CFLAGS = -g3
SPREFIX = source/
TPREFIX = tests/


.PHONY:	all
all:	oss.o user_process.o my_timer.o shared_mem.o random_num.o  resources.o process_table.o
	$(CC) $(CFLAGS) -o oss oss.o  my_timer.o shared_mem.o resources.o process_table.o
	$(CC) $(CFLAGS) -o user_process user_process.o my_timer.o shared_mem.o random_num.o resources.o 

oss.o: $(SPREFIX)oss.c $(SPREFIX)oss.h
	$(CC) $(CFLAGS) -c $(SPREFIX)oss.c 

user_process.o: $(SPREFIX)user_process.c $(SPREFIX)user_process.h
	$(CC) $(CFLAGS) -c $(SPREFIX)user_process.c 

my_timer.o: $(SPREFIX)my_timer.c $(SPREFIX)my_timer.h
	$(CC) $(CFLAGS) -c $(SPREFIX)my_timer.c

user.o:	$(SPREFIX)user.c $(SPREFIX)user.h $(SPREFIX)my_timer.h $(SPREFIX)shared_mem.h $(SPREFIX)random_num.h
	$(CC) $(CFLAGS) -c $(SPREFIX)user.c 

log_messages.o: $(SPREFIX)log_messages.c $(SPREFIX)log_messages.h $(SPREFIX)process_table.h $(SPREFIX)my_timer.h
	$(CC) $(CFLAGS) -c $(SPREFIX)log_messages.c

multi_level_feedback_queue.o: $(SPREFIX)multi_level_feedback_queue.c $(SPREFIX)multi_level_feedback_queue.h $(SPREFIX)process_table.h
	$(CC) $(CFLAGS) -c $(SPREFIX)multi_level_feedback_queue.c

process_table.o: $(SPREFIX)process_table.c $(SPREFIX)process_table.h $(SPREFIX)my_timer.h $(SPREFIX)resources.h
	$(CC) $(CFLAGS) -c $(SPREFIX)process_table.c

shared_mem.o:	$(SPREFIX)shared_mem.c $(SPREFIX)shared_mem.h
	$(CC) $(CFLAGS) -c $(SPREFIX)shared_mem.c

random_num.o: $(SPREFIX)random_num.c $(SPREFIX)random_num.h
	$(CC) $(CFLAGS) -c $(SPREFIX)random_num.c

resources.o:	$(SPREFIX)resources.c $(SPREFIX)resources.h
	$(CC) $(CFLAGS) -c $(SPREFIX)resources.c

.PHONY:	all_tests
all_tests:	timer_test test_log test_mlfq 

timer_test: timer_test.o my_timer.o 
	$(CC) $(CFLAGS) -o timer_test timer_test.o my_timer.o

test_log: log_test.o log_messages.o process_table.o my_timer.o
	$(CC) $(CFLAGS) -o test_log log_test.o log_messages.o process_table.o my_timer.o

test_mlfq: test_mlfq.o multi_level_feedback_queue.o process_table.o my_timer.o
	$(CC) $(CFLAGS) -c tests/test_mlfq.c
	$(CC) $(CFLAGS) -o test_mlfq test_mlfq.o multi_level_feedback_queue.o process_table.o my_timer.o

timer_test.o: timer_test.c $(SPREFIX)my_timer.h
	$(CC) $(CFLAGS) -c $(TPREFIX)timer_test.c

log_test.o: test_log.c $(SPREFIX)oss.h $(SPREFIX)process_table.h $(SPREFIX)my_timer.h $(SPREFIX)log_messages.h 
	$(CC) $(CFLAGS) -c $(TPREFIX)log_test.c 

.PHONY: clean 
clean: 
	/bin/rm -f *.o user oss
