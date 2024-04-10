

#ifndef RESOURCES_H
#define RESOURCES_H


#include <stdio.h>

static int maxResource = 20;
static int resourceListSize = 20;

typedef struct {
  int size;
  char id[20];
  int max[20];
} Max_Allocation_Table;

void initialize_max_allocation_table(Max_Allocation_Table*);
void print_max_allocation_table(Max_Allocation_Table);

#endif