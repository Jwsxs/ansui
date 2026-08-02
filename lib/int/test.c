#include <stdio.h>

void *_imalloc(ssize_t size);

extern unsigned char* heap_start;

int main(int argc, char* argsv[]) {
  int *t1 = _imalloc(sizeof(int)); // 4

  int *t2 = _imalloc(sizeof(char)); // 1

  int *t3 = _imalloc(sizeof(double)); // 8

  int* t4 = _imalloc(sizeof(float)); // 4

  printf("%p == HEAP_START\n\n%p\n%p\n%p\n", heap_start, t1, t2, t3);

  for (int i = 0; i < 8*4; i++) {
    printf("%d ", *(heap_start + i));
  }
  
  return 0;
}
