/*
  Author:	Carl Grissom
  Date:	03/16/2024
  Filename:	multi_level_feedback_queue.h

  Description:

*/

#ifndef MULTI_LEVEL_FEEDBACK_QUEUE_H
#define MULTI_LEVEL_FEEDBACK_QUEUE_H
#include <stdio.h>

#include "process_table.h"  

typedef struct{
  PCB* level[3][20];
  int head[3];
  int tail[3];
} N_MLFQ;

void print_mlfq(N_MLFQ mlfq);
void initialize_n_mlfq(N_MLFQ* mlfq);

int add_new_process_to_mlfq(PCB* process, N_MLFQ* mlfq);
int add_process_to_level(PCB* process, N_MLFQ* mlfq, int level);
int get_next_process_from_mlfq(PCB* nextProcess, N_MLFQ* mlfq);
#endif