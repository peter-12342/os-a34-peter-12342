
#include "kernel/types.h"
#include "user/user.h"
#include "user/uthread.h"

static int counter = 0;

void
worker(void *arg)
{
  int n = *(int *)arg;

  printf("Thread %d: start, arg=%d\n", thread_self(), n);
  counter++;

  thread_yield();

  printf("Thread %d: finished\n", thread_self());
}

int
main(void)
{
  int a = 10;
  int b = 20;

  thread_init();

  printf("Main thread ID: %d\n", thread_self());

  
  // Yield when no other threads exist.
  thread_yield();

  if(thread_self() != 0){
    printf("FAIL: single-thread yield\n");
    exit(1);
  }

  // Cannot join yourself.
  if(thread_join(0) != -1){
    printf("FAIL: self join\n");
    exit(1);
  }

  // Reject invalid thread IDs.
  if(thread_join(-1) != -1 ||
     thread_join(8) != -1 ||
     thread_join(99) != -1){
    printf("FAIL: invalid thread ID\n");
    exit(1);
  }

  printf("Basic edge cases passed\n");


  int t1 = thread_create(worker, &a);
  int t2 = thread_create(worker, &b);



  if(t1 != 1 || t2 != 2){
    printf("FAIL: thread creation\n");
    exit(1);
  }

  printf("Created threads %d and %d\n", t1, t2);

  thread_yield();

  if(thread_self() != 0){
    printf("FAIL: main thread ID\n");
    exit(1);
  }

  if(thread_join(t1) != 0 ||
     thread_join(t2) != 0){
    printf("FAIL: thread_join\n");
    exit(1);
  }

  if(counter != 2){
    printf("FAIL: shared counter\n");
    exit(1);
  }

  if(thread_join(t1) != -1){
    printf("FAIL: joining unused slot\n");
    exit(1);
  }

  int t3 = thread_create(worker, &a);

  if(t3 != 1){
    printf("FAIL: slot reuse\n");
    exit(1);
  }

  if(thread_join(t3) != 0){
    printf("FAIL: joining reused slot\n");
    exit(1);
  }

  printf("All basic thread tests passed\n");
  exit(0);
}

