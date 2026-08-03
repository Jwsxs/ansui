#include <stdio.h>

void *_imalloc(ssize_t size);

extern unsigned char* heap_start;

int main(int argc, char* argsv[]) {
  int *t1 = _imalloc(sizeof(int) * 6); // 4
  double *t2 = _imalloc(sizeof(double)); // 4
  int* t3 = _imalloc(sizeof(int));
  t1[1] = 50;
  t1[4] = 29;
  t1[5] = 42;
  t2[0] = 18;

  printf("%p == HEAP_START\n\n%p %p %p\n", heap_start, t1, t2, t3);

  for (int i = 0; i < 8*10; i++) {
    printf("%p\t", (heap_start + i));
    if ((i + 1) % 8 == 0) printf("\n");
  }
  
  return 0;
}
