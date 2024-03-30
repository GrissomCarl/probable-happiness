/*
  Author:	Carl Grissom
  Date:	03/16/2024
  Filename:	multi_level_feedback_queue.h

  Description:

*/

#ifndef MULTI_LEVEL_FEEDBACK_QUEUE_H
#define MULTI_LEVEL_FEEDBACK_QUEUE_H

#include "process_table.h"

PCB* mlfq[3][20];

int add_new_process_to_mlfq(PCB* process);
int move_process_to_next_level(PCB* process);
int get_next_process_from_mlfq(PCB* process);


#endif