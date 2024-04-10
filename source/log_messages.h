/*
  Author:	Carl Grissom
  Date:	03/29/2024
  Filename:	log_messages.h

  Description: declarations for log messages 

*/

#ifndef LOG_MESSAGES_H
#define LOG_MESSAGES_H

#include <stdio.h>
#include <stdarg.h>

#include "oss.h"
#include "process_table.h"
#include "my_timer.h"

// print no more than 10k lines to a file
int lfprintf(FILE *stream,const char *format, ... );

int log_send_message(FILE *fd, int pid, My_Timer p_time, char *name);
int log_receive_message(FILE *, int pid, unsigned nano, char *name);
int log_termination_message(FILE *fd, int pid, char *name);
int log_dispatched_process_message(FILE *fd, int pid, int queue, My_Timer time, char *name);
int log_dispatch_time_message(FILE *fd, int nano, char *name);
int log_process_generation_message(FILE *fd, int pid, int queue, My_Timer time, char* name);
int log_moving_process_message(FILE *fd, int pid, int level, char *name);
int log_unblocking_process_message(FILE *fd, int pid, My_Timer p_time, char *name);
int log_blocked_process_message(FILE* fd, int pid, char* name);
int log_partial_time_slice_used_message(FILE* fd, char* name);

int print_status(FILE* fd, My_Timer time, char *name);
int print_process_table(FILE *fd, PCB table[], int tableSize);
int print_status_update_on_time(FILE *fd, PCB processTable[], My_Timer time, char *name, int p_table_size);

#endif //

