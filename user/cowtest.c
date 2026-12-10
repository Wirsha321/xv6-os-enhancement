#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
  int *value;
  int pid;
  int status;

  value = (int *)sbrk(4096);
  if (value == (int *)-1) {
    printf("COWTEST: memory allocation failed\n");
    exit(1);
  }

  *value = 100;

  printf("COWTEST: Parent initial value = %d\n", *value);

  pid = fork();

  if (pid < 0) {
    printf("COWTEST: fork failed\n");
    exit(1);
  }

  if (pid == 0) {
    *value = 200;
    printf("COWTEST: Child changed value = %d\n", *value);
    exit(0);
  }

  wait(&status);

  printf("COWTEST: Parent value after child = %d\n", *value);

  if (*value == 100) {
    printf("COWTEST PASSED\n");
    exit(0);
  }

  printf("COWTEST FAILED\n");
  exit(1);
}
