#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
  int *value;
  int pid;
  int status;
  int i;

  value = (int *)sbrk(4096);
  if (value == (int *)-1)
    exit(1);

  *value = 100;

  for (i = 0; i < 3; i++) {
    pid = fork();

    if (pid < 0) {
      printf("COWMULTI: fork failed\n");
      exit(1);
    }

    if (pid == 0) {
      *value = 200 + i;
      printf("Child %d value = %d\n", i + 1, *value);
      exit(0);
    }
  }

  for (i = 0; i < 3; i++)
    wait(&status);

  printf("Parent value = %d\n", *value);

  if (*value == 100) {
    printf("COWMULTI PASSED\n");
    exit(0);
  }

  printf("COWMULTI FAILED\n");
  exit(1);
}
