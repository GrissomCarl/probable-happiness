/*
  Author:	Carl Grissom
  Date:	04/22/2024
  Filename:	test_up.c

  Description:

*/

#include "../source/user_process.c"

int main(int argc, char const *argv[])
{
  srand(getpid());
  printf("starting user process tests\n");
  test();

  for (int i = 1; i < 100; i++) {
    printf("%d ", getRequest());
    if (i % 10 == 0) {
      printf("\n");
    }
  } 
  printf("\n");
  return 0;
}
