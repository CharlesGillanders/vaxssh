#include <stdio.h>
static inline int twice(int x) { return 2 * x; }
int main(void) { printf("inline ok %d\n", twice(21)); return 1; }
