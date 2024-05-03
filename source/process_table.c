/*
  Author:	Carl Grissom
  Date:	03/13/2024
  Filename:	process_table.c

  Description:

*/

#include "process_table.h"

BlockedProcess generate_blocked_process(int index, int page, int rtype, int sec, int nano)
{
  BlockedProcess temp = {index, page, rtype, sec, nano};
  return temp;
}

void initialize_blocked_queue(BlockedQueue* bq) {
  *bq = (BlockedQueue){20,0,0,{0}};
}

void initialize_process_table(ProcessTable *p)
{
  p->size = 20;
  for (int i = 0; i < p->size; i++)
  {
    p->process[i].pid = 0;
    p->process[i].occupied = 0;
    p->process[i].startSeconds = 0;
    p->process[i].startNano = 0;
    initialize_process_page_table(&p->process[i].page);
  }
}

void add_process_to_table(ProcessTable * pt, PCB p) {
  int index = get_empty_process_index(*pt);
  pt->process[index] = p;
}

void remove_process_from_table(ProcessTable *pt, int index) {
  pt->process[index].occupied = 0;
}

void block_process_in_table(ProcessTable *pt, pid_t pid) {
  int index = find_process_index((*pt), pid);
  pt->process[index].blocked = 1;
}

int get_empty_process_index(ProcessTable pt)
{
  static int currentIndex = 0;
  int open = -1;
  for (int x = 0; x <= pt.size; x++)
  {
    int i = (x + currentIndex) % pt.size;
    if (pt.process[i].occupied == 0)
    {
      open = i;
      break;
    }
  }
  currentIndex = open;
  return open;
}

int get_next_running_process(ProcessTable pt)
{
  static int currentIndex = 0;
  int runable = -1;
  for (int x = 1; x <= pt.size + 1; x++)
  {
    int i = (x + currentIndex) % pt.size;
    if (pt.process[i].occupied == 1 && pt.process[i].blocked == 0)
    {
      runable = i;
      break;
    }
  }
  currentIndex = runable;
  return runable;
}

int find_process_index(ProcessTable pt, int pid)
{
  int found = -1;
  for (int i = 0; i < pt.size; i++)
  {
    if (pid == pt.process[i].pid)
    {
      found = i;
      break;
    }
  }
  return found;
}

void initialize_page(Page* p){
  p->id = 0;
  p->dirtyBit = 0;
  p->occupied = 0;
  p->scBit = 0;
}

void initialize_frame_table(FrameTable* ft){
  ft->size = 256;
  ft->nextFrame = 0;
  for (int i = 0; i < ft->size; i++) {
    initialize_page(&ft->page[i]);
  }
}

void initialize_process_page_table(PageTable* pt) {
  pt->size = 64;
  for (int i = 0; i < pt->size; i++) {
    pt->page[i] = -1;
  }
}

void print_process(FILE *fd, PCB process) {
  int occupied = process.occupied;     
  int pid = process.pid;        
  int strtSec = process.startSeconds; 
  int strtNano = process.startNano;    
  int blocked = process.blocked;
  char *format = "pid: %d occupied: %d start time: %u:%09u blocked: %d\n";
  fprintf(fd, format, pid, occupied, strtSec, strtNano, blocked);
}


void print_frame_page(FILE* fd, Page p) {
  char * format = "%d %d %d %d";
  fprintf(fd, format, p.occupied, p.id, p.dirtyBit, p.scBit);
}

void print_process_page_table(FILE* fd, int pid, PageTable pgt[]){
  fprintf(fd, "%*sProcess %d Page Table %*s\n", 14, "_", pid, 29, "_");
  fprintf(fd, "| %3d ", pgt->page[0]);
  for (int i = 1; i < pgt->size;  i++) {
    fprintf(fd, "| %3d ", pgt->page[i]);
    if (0 == (i % 13)) {
      fprintf(fd, "|\n");
    }
  } 
  fprintf(fd, "|\n");
}

void print_frame_table(FILE* fd, FrameTable ft) {
  fprintf(fd,"%*sFrame Table%*s\n", 19, "_", 24, "_");
  fprintf(fd, "| Frame | Occupied |   PID   | DB | SCB | Next Frame |\n");
  char* format = "|  %.3d  |     %d    | %.7ld |  %d |  %d  |     %c      |\n";
  char nfc; // next frame char
  for (int i = 0; i < ft.size; i++){
    nfc = (i == ft.nextFrame) ? '*':' ';
    Page p = ft.page[i];
    fprintf(fd, format, i, p.occupied, p.id, p.dirtyBit, p.scBit, nfc);
  }
}

void print_process_table(FILE * fd, ProcessTable pt) {
  
  for (int i = 0; i < pt.size; i++){
    print_process(fd, pt.process[i]);
  }
}