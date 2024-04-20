/*
  Author:	Carl Grissom
  Date:	04/20/2024
  Filename:	user_process.c

  Description:

*/

#include "user_process.h"

int main(int argc, char const *argv[])
{

  /* attach shared memory */

  /* attach message queue */

  /* variable declarations */
  int terminated = 1;
  /* main loop */
  do {
  /* get random memory location 0 - 64K */
  /* determine read or write */
  /* send request to oss */
  /* wait for response */
  /* check for termination */
  } while ( !(terminated) );
  /* end main loop */

shutdown:
  /* detach shared memory */
  
  /* detach message queue */

  return 0;
}
