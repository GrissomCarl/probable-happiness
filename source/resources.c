


#include "resources.h"


void initialize_max_allocation_table(Max_Allocation_Table * temp) {
  temp->size = resourceListSize;
  for (int i = 0; i < resourceListSize; i++){
    temp->id[i] = 'a' + i;
    temp->max[i] = maxResource;
  }
}

void print_max_allocation_table(Max_Allocation_Table a)
{
  for (int i = 0; i < maxResource; i++) {
    printf("%c: %d\n", a.id[i], a.max[i]);
  }

}