/*
  Author:	Carl Grissom
  Date:	04/14/2024
  Filename:	resources.c

  Description: implementation of resources

*/


#include "resources.h"


void initialize_allocation_table(Allocation_Table * temp) {
  temp->size = resourceListSize;
  for (int i = 0; i < resourceListSize; i++){
    temp->id[i] = 'a' + i;
    temp->max[i] = maxResource;
  }
}

void print_allocation_table(Allocation_Table a)
{
  for (int i = 0; i < maxResource; i++) {
    printf("%c: %d\n", a.id[i], a.max[i]);
  }

}

Allocation_Table copy_allocation_table(Allocation_Table a) {
  return a;
}