#include "kernel/types.h"
#include "user/user.h"
#include "user/uthread.h"

#define ITERATIONS 100

static struct mutex lock = {0};
static int counter = 0;

void
worker(void *arg)
{
  for (int i = 0; i < ITERATIONS; i++) {
    mutex_lock(&lock);

    int temp = counter;

    // Force another thread to run while
    // this thread holds the lock.
    thread_yield();

    counter = temp + 1;

    mutex_unlock(&lock);

    thread_yield();
  }
}

int
main(void)
{
  thread_init();

  int t1 = thread_create(worker, 0);
  int t2 = thread_create(worker, 0);
  int t3 = thread_create(worker, 0);

  if (t1 < 0 || t2 < 0 || t3 < 0) {
    printf("Thread creation failed\n");
    exit(1);
  }

  thread_join(t1);
  thread_join(t2);
  thread_join(t3);

  printf("Expected counter: %d\n", 3 * ITERATIONS);
  printf("Actual counter:   %d\n", counter);

  if (counter == 3 * ITERATIONS)
    printf("Mutex test: PASS\n");
  else
    printf("Mutex test: FAIL\n");

  exit(0);
}