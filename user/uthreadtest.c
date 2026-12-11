#include "kernel/types.h"
#include "user/user.h"
#include "user/uthread.h"

void
worker(void *arg)
{
  printf("Thread %d running\n", thread_self());
}

int
main(void)
{
  int tids[7];

  thread_init();

  // Fill every available thread slot.
  for (int i = 0; i < 7; i++) {
    tids[i] = thread_create(worker, 0);
    printf("Created thread %d\n", tids[i]);
  }

  // Attempt to exceed the thread limit.
  if (thread_create(worker, 0) == -1)
    printf("Thread limit: PASS\n");
  else
    printf("Thread limit: FAIL\n");

  // Test invalid joins.
  if (thread_join(-1) == -1 &&
      thread_join(8) == -1 &&
      thread_join(0) == -1)
    printf("Invalid joins: PASS\n");
  else
    printf("Invalid joins: FAIL\n");

  // Wait for all seven threads.
  for (int i = 0; i < 7; i++) {
    if (thread_join(tids[i]) != 0) {
      printf("Join: FAIL\n");
      exit(1);
    }
  }

  printf("Join all threads: PASS\n");

  // Attempt to join a thread that no longer exists.
  if (thread_join(1) == -1)
    printf("Repeated join: PASS\n");
  else
    printf("Repeated join: FAIL\n");

  // Check whether a freed slot can be reused.
  int tid = thread_create(worker, 0);

  if (tid == 1)
    printf("Slot reuse: PASS\n");
  else
    printf("Slot reuse: FAIL\n");

  thread_join(tid);

  // Yield with no other runnable threads.
  thread_yield();
  printf("Yield with no other threads: PASS\n");

  exit(0);
}