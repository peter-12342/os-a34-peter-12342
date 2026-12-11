
#include "kernel/types.h"
#include "user/user.h"
#include "user/uthread.h"

#define N 7

static int ids[N];
static int completed = 0;
static int errors = 0;
static uint64 stack_addresses[N];

void
worker(void *arg)
{
  int id = *(int *)arg;
  volatile int local = 1000 + id;

  stack_addresses[id - 1] = (uint64)&local;

  for(int i = 0; i < 5; i++){
    if(local != 1000 + id ||
       thread_self() != id)
      errors++;

    thread_yield();

    if(local != 1000 + id ||
       thread_self() != id)
      errors++;
  }

  completed++;
}

int
main(void)
{
  thread_init();

  int tids[N];

  for(int i = 0; i < N; i++){
    ids[i] = i + 1;
    tids[i] = thread_create(worker, &ids[i]);

    if(tids[i] != i + 1){
      printf("FAIL: creation of thread %d\n", i + 1);
      exit(1);
    }
  }

  if(thread_create(worker, &ids[0]) != -1){
    printf("FAIL: 8-thread limit\n");
    exit(1);
  }

  printf("Created 7 workers plus main\n");

  for(int i = 0; i < N; i++){
    if(thread_join(tids[i]) != 0){
      printf("FAIL: join %d\n", tids[i]);
      exit(1);
    }
  }

  if(completed != N || errors != 0){
    printf("FAIL: completed=%d errors=%d\n",
           completed, errors);
    exit(1);
  }

  for(int i = 0; i < N; i++){
    for(int j = i + 1; j < N; j++){
      if(stack_addresses[i] == stack_addresses[j]){
        printf("FAIL: shared stack address\n");
        exit(1);
      }
    }
  }

  printf("PASS: 8-thread limit\n");
  printf("PASS: register and local preservation\n");
  printf("PASS: separate thread stacks\n");
  printf("PASS: all threads completed\n");

  exit(0);
}

