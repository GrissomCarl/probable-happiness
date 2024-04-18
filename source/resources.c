/*
  Author:	Carl Grissom
  Date:	04/14/2024
  Filename:	resources.c

  Description: implementation of resources

*/


#include "resources.h"


void initialize_max_allocation_table(Allocation_Table * temp) {
  temp->size = resourceListSize;
  for (int i = 0; i < resourceListSize; i++){
    temp->max[i] = maxResource;
  }
}

void initialize_empty_allocation_table(Allocation_Table *a) {
  a->size = resourceListSize;
  for (int i = 0; i < resourceListSize; i++){
    a->max[i] = 0;
  }
}

void print_allocation_table(Allocation_Table a)
{
  for (int i = 0; i < maxResource; i++) {
    printf("%d: %d\n", i, a.max[i]);
  }

}

Allocation_Table copy_allocation_table(Allocation_Table a) {
  return a;
}