#include <stdio.h>

void *_imalloc(ssize_t size);

extern unsigned char* heap_start;

char* print_bits(unsigned char b);

int main(int argc, char* argsv[]) {
  int *t1 = _imalloc(sizeof(int)); // 4
  double *t2 = _imalloc(sizeof(double)); // 4
  long* t3 = _imalloc(sizeof(long));

  printf("%p == HEAP_START\n\n%p %p %p\n", heap_start, t1, t2, t3);

  for (int i = 0; i < 8*10; i++) {
    //printf("%p %s", (heap_start + i));
    for (int j = 7; j >= 0; j--) {
		printf("%c", (*heap_start + i >> j) & 1 ? '1' : '0');
    }
    printf(" ");
	if ((i % 8) == 0) printf("\n");
  }
  return 0;
}
