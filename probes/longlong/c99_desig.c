#include <stdio.h>
struct s { int a, b, c; };
int main(void) { struct s v = { .c = 3, .a = 1 }; int arr[4] = { [2] = 7 }; printf("designated ok %d %d %d\n", v.a, v.c, arr[2]); return 1; }
