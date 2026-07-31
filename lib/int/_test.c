#include <stdio.h>

extern void* _imalloc(ssize_t _namnt);

int main() {
	int* x = _imalloc(5 * sizeof(int));

	printf("x: %p, %d", x, *x);
	return 0;
}
