/******************************************************************************
* Author: Carl Grissom
* Date: 01/25/2024
* Filename: user.c
*
* Description:
* CMP_SCI-4760 Project 1
* user accepts a int argument and loops that many times. 
* each loop prints pid ppid and iteration sleeps and prints again.
* 
* ./user 5
*
* loop will run 5 times 
******************************************************************************/

#include <stdio.h>
#include <unistd.h>


void user(int iter){
  /*
    simple user process prints pid ppid and loop iteration sleeps and prints again
  */

    for (int i = 1; i <= iter; i++) {
        
        printf("USER PID:%d PPID:%d Iteration:%d before sleeping\n", getpid(), getppid(), i);
        
        sleep(1);
        
        printf("USER PID:%d PPID:%d Iteration:%d after sleeping\n", getpid(), getppid(), i);
    }

}

int main(int argc, char const *argv[]) {

  // check args 
  int sscf_ret = 0;
  int iter = 0;
  if (2 != argc) {
     // error invalid number of argumnets
     // todo: error handling
    return -1;
  }
   
  if (1 == (sscf_ret = sscanf(argv[1], "%d", &iter))){
    user(iter);  
  } else {
    // error input not accepted
    // todo: error handling
    return -2;
  }
    
  
  return 0;
}
