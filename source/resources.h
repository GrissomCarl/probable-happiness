/*
  Author:	Carl Grissom
  Date:	04/14/2024
  Filename:	resources.h

  Description: declarations for resources

*/

#ifndef RESOURCES_H
#define RESOURCES_H


#include <stdio.h>

static int maxResource = 20;
static const int resourceListSize = 10;

typedef struct {
  int size;
  int max[10];
} Allocation_Table;

void initialize_max_allocation_table(Allocation_Table*);
void initialize_empty_allocation_table(Allocation_Table *) ;
void print_allocation_table(Allocation_Table);
Allocation_Table copy_allocation_table(Allocation_Table);

#endif