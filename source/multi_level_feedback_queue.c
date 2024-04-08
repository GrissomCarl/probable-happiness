/*
  Author:	Carl Grissom
  Date:	03/16/2024
  Filename:	multi_level_feedback_queue.c

  Description:

*/

#include "multi_level_feedback_queue.h"

void print_mlfq(N_MLFQ mlfq)
{
  printf("mlfq:\n");
  for (int i = 0; i < 3; i++)
  {
    printf("queue layer %d, head: %d tail: %d - ", i, mlfq.head[i], mlfq.tail[i]);
    for (int j = 0; j < 20; j++)
    {
      printf("%p ", mlfq.level[i][j]);
    }
    printf("\n");
  }
}

void initialize_n_mlfq(N_MLFQ *mlfq)
{
  for (int x = 0; x < 3; x++)
  {
    mlfq->head[x] = 0;
    mlfq->tail[x] = 0;
    for (int y = 0; y < 20; y++)
    {
      mlfq->level[x][y] = NULL;
    }
  }
}

int add_new_process_to_mlfq(PCB* process, N_MLFQ *mlfq)
{
  mlfq->level[0][mlfq->tail[0]] = process;
  mlfq->tail[0] = (mlfq->tail[0] + 1) % 20;
  return 0;
}

int add_process_to_level(PCB* process, N_MLFQ *mlfq, int level)
{
  if (2 < level)
  {
    level = 2;
  }
  mlfq->level[level][mlfq->tail[level]] = process;
  mlfq->tail[level] = ((mlfq->tail[level] + 1) % 20);
  return 0;
}

int get_next_process_from_mlfq(PCB* nextProcess, N_MLFQ *mlfq)
{
  int found = -1;
  for (int i = 0; i < 3; i++)
  {
    if (mlfq->head[i] != mlfq->tail[i])
    {
      (*nextProcess) = *mlfq->level[i][mlfq->head[i]];
      mlfq->level[i][mlfq->head[i]] = NULL;
      mlfq->head[i] = ((mlfq->head[i] + 1) % 20);
      found = i;
      break;
    }
  }

  return found;
}
