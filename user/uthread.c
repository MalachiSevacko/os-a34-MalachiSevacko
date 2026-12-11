#include "kernel/types.h"
#include "user/user.h"
#include "user/uthread.h"

#define MAX_THREADS 8
#define STACK_SIZE 8192

enum thread_state {
  UNUSED,
  RUNNABLE,
  RUNNING,
  EXITED
};

// Register layout must match uthread_switch.S.
struct context {
  uint64 ra;
  uint64 sp;
  uint64 s0;
  uint64 s1;
  uint64 s2;
  uint64 s3;
  uint64 s4;
  uint64 s5;
  uint64 s6;
  uint64 s7;
  uint64 s8;
  uint64 s9;
  uint64 s10;
  uint64 s11;
};

struct thread {
  enum thread_state state;
  struct context context;
  void *stack;
  void (*fn)(void *);
  void *arg;
};

static struct thread threads[MAX_THREADS];
static int current;

extern void thread_switch(struct context *old,
                          struct context *new);

// Entry point for newly created threads.
static void
thread_start(void)
{
  threads[current].fn(threads[current].arg);
  thread_exit();
}

// Initialize the main thread.
void
thread_init(void)
{
  memset(threads, 0, sizeof(threads));

  current = 0;
  threads[0].state = RUNNING;
}

// Create a new thread.
int
thread_create(void (*fn)(void *), void *arg)
{
  for (int i = 1; i < MAX_THREADS; i++) {
    if (threads[i].state != UNUSED)
      continue;

    struct thread *t = &threads[i];

    t->stack = malloc(STACK_SIZE);
    if (t->stack == 0)
      return -1;

    t->fn = fn;
    t->arg = arg;

    memset(&t->context, 0, sizeof(t->context));

    t->context.ra = (uint64)thread_start;
    t->context.sp = ((uint64)t->stack + STACK_SIZE)
                    & ~15UL;

    t->state = RUNNABLE;

    return i;
  }

  return -1;
}

// Switch to the next runnable thread.
void
thread_yield(void)
{
  int old = current;

  for (int i = 1; i < MAX_THREADS; i++) {
    int next = (old + i) % MAX_THREADS;

    if (threads[next].state != RUNNABLE)
      continue;

    if (threads[old].state == RUNNING)
      threads[old].state = RUNNABLE;

    threads[next].state = RUNNING;
    current = next;

    thread_switch(&threads[old].context,
                  &threads[next].context);

    return;
  }
}

// Terminate the current thread.
void
thread_exit(void)
{
  threads[current].state = EXITED;

  thread_yield();

  // No runnable threads remain.
  exit(0);
}

// Wait for another thread to exit.
int
thread_join(int tid)
{
  if (tid < 0 || tid >= MAX_THREADS ||
      tid == current ||
      threads[tid].state == UNUSED)
    return -1;

  while (threads[tid].state != EXITED) {
    thread_yield();

    if (threads[tid].state == UNUSED)
      return -1;
  }

  if (threads[tid].stack != 0)
  free(threads[tid].stack);
  memset(&threads[tid], 0, sizeof(threads[tid]));

  return 0;
}

// Return the current thread ID.
int
thread_self(void)
{
  return current;
}

void
mutex_lock(struct mutex *m)
{
  while (__sync_lock_test_and_set(&m->locked, 1))
    thread_yield();
}

void
mutex_unlock(struct mutex *m)
{
  __sync_lock_release(&m->locked);
}