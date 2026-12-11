
#include "kernel/types.h"
#include "user/user.h"
#include "user/uthread.h"

#define NTHREADS 7
#define ITERATIONS 100

static struct mutex lock = {0};
static int counter = 0;
static int errors = 0;
static int inside = 0;

void
worker(void *arg)
{
  int id = *(int *)arg;

  for(int i = 0; i < ITERATIONS; i++){
    mutex_lock(&lock);

    inside++;

    if(inside != 1)
      errors++;

    int old = counter;

    // Force another thread to run while
    // this thread holds the mutex.
    thread_yield();

    counter = old + 1;

    inside--;

    mutex_unlock(&lock);

    // Give other workers a chance to run.
    thread_yield();
  }

  printf("Thread %d completed\n", id);
}

int
main(void)
{
  int ids[NTHREADS];
  int tids[NTHREADS];

  thread_init();

  for(int i = 0; i < NTHREADS; i++){
    ids[i] = i + 1;
    tids[i] = thread_create(worker, &ids[i]);

    if(tids[i] != i + 1){
      printf("FAIL: thread creation\n");
      exit(1);
    }
  }

  for(int i = 0; i < NTHREADS; i++){
    if(thread_join(tids[i]) != 0){
      printf("FAIL: thread_join\n");
      exit(1);
    }
  }

  printf("Final counter: %d\n", counter);
  printf("Expected: %d\n", NTHREADS * ITERATIONS);

  if(counter != NTHREADS * ITERATIONS ||
     errors != 0 || inside != 0){
    printf("FAIL: mutex synchronization\n");
    exit(1);
  }

  printf("All mutex tests passed\n");
  exit(0);
}

