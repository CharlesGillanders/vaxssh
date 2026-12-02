#include <stdio.h>
struct p { int x, y; };
static int sum(struct p q) { return q.x + q.y; }
int main(void) { printf("compound literal ok %d\n", sum((struct p){ 3, 4 })); return 1; }
