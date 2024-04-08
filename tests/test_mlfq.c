/*
  Author:	Carl Grissom
  Date:	03/30/2024
  Filename:	test_mlfq.c

  Description: test file for multi level feedback queue

*/

#include <stdio.h>

#include "../multi_level_feedback_queue.h"
#include "../random_num.h"

int main(int argc, char const *argv[])
{
  PCB processTable[20];
  initialize_process_table(processTable, 20);

  for (int i = 0; i < 20; i++) {
    processTable[i].occupied = 1;
    processTable[i].pid = i + 200;
  }

  print_pcb(stdout, processTable, 20);
  
  N_MLFQ mlfq;

  initialize_n_mlfq(&mlfq);

  add_new_process_to_mlfq(&processTable[0], &mlfq);
  add_new_process_to_mlfq(&processTable[2], &mlfq);
  add_new_process_to_mlfq(&processTable[6], &mlfq);

  add_process_to_level(&processTable[8], &mlfq, 1);
  add_process_to_level(&processTable[9], &mlfq, 0);
  add_process_to_level(&processTable[10], &mlfq, 2);
  add_process_to_level(&processTable[1], &mlfq, 1);
  add_process_to_level(&processTable[3], &mlfq, 2);

  print_mlfq(mlfq);

  
  PCB nextProcess = {0};
  
  while (-1 < get_next_process_from_mlfq(&nextProcess, &mlfq)) {
    print_process(nextProcess);
  }

  print_mlfq(mlfq);

  return 0;
}
