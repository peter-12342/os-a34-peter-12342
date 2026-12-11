
#include "kernel/types.h"
#include "user/user.h"
#include "user/uthread.h"

#define MAX_THREADS 8
#define STACK_SIZE 8192

enum thread_state {
  UNUSED,
  RUNNABLE,
  FINISHED
};

struct context {
  uint64 ra;
  uint64 sp;
  uint64 s[12];
};

struct thread {
  enum thread_state state;
  struct context context;
  void *stack;
  void (*fn)(void *);
  void *arg;
};

static struct thread threads[MAX_THREADS];
static int current_thread = 0;
static int initialized = 0;

extern void thread_switch(struct context *old,
                          struct context *new);

void thread_exit(void) __attribute__((noreturn));

static int
next_runnable(void)
{
  for(int i = 1; i < MAX_THREADS; i++){
    int tid = (current_thread + i) % MAX_THREADS;

    if(threads[tid].state == RUNNABLE)
      return tid;
  }

  return -1;
}

static void
thread_start(void)
{
  int tid = current_thread;

  threads[tid].fn(threads[tid].arg);
  thread_exit();
}

void
thread_init(void)
{
  if(initialized)
    return;

  memset(threads, 0, sizeof(threads));

  threads[0].state = RUNNABLE;
  current_thread = 0;
  initialized = 1;
}



int
thread_create(void (*fn)(void *), void *arg)
{
  if(!initialized)
    return -1;

  int tid;

  for(tid = 1; tid < MAX_THREADS; tid++){
    if(threads[tid].state == UNUSED)
      break;
  }

  if(tid == MAX_THREADS)
    return -1;

  void *stack = malloc(STACK_SIZE);

  if(stack == 0)
    return -1;

  struct thread *t = &threads[tid];

  memset(t, 0, sizeof(*t));

  t->stack = stack;
  t->fn = fn;
  t->arg = arg;

  uint64 sp = (uint64)stack + STACK_SIZE;
  sp &= ~((uint64)15);

  t->context.sp = sp;
  t->context.ra = (uint64)thread_start;
  t->state = RUNNABLE;

  return tid;
}






void
thread_yield(void)
{
  if(!initialized)
    return;

  int next = next_runnable();

  if(next < 0)
    return;

  int old = current_thread;
  current_thread = next;

  thread_switch(&threads[old].context,
                &threads[next].context);
}

void
thread_exit(void)
{
  if(!initialized || current_thread == 0)
    exit(0);

  threads[current_thread].state = FINISHED;

  int next = next_runnable();

  if(next < 0)
    exit(0);

  int old = current_thread;
  current_thread = next;

  thread_switch(&threads[old].context,
                &threads[next].context);

  // A finished thread must never resume.
  exit(1);
}

int
thread_join(int tid)
{
  if(!initialized || tid <= 0 ||
     tid >= MAX_THREADS || tid == current_thread)
    return -1;

  if(threads[tid].state == UNUSED)
    return -1;

  while(threads[tid].state != FINISHED)
    thread_yield();

  free(threads[tid].stack);
  memset(&threads[tid], 0, sizeof(threads[tid]));

  return 0;
}

int
thread_self(void)
{
  if(!initialized)
    return -1;

  return current_thread;
}





void
mutex_lock(struct mutex *m)
{
  while(__sync_lock_test_and_set(&m->locked, 1))
    thread_yield();
}

void
mutex_unlock(struct mutex *m)
{
  __sync_lock_release(&m->locked);
}

