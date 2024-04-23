/*
  Author:	Carl Grissom
  Date:	04/22/2024
  Filename:	user_main.c

  Description:

*/

#include "user_process.h"

// declare sigterm handler

int main(int argc, char const *argv[])
{

  /* attach shared memory */

  /* attach message queue */

  /* variable declarations */
  int terminated = 0;
  /* main loop */
  do {

  //sndBuffer.message = getRequest();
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

// define sigterm handler