#include <stdio.h>
int main(void) { int n = 5; int a[n]; a[4] = 9; printf("vla ok %d\n", a[4]); return 1; }
