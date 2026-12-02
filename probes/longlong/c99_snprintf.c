#include <stdio.h>
int main(void) { char b[8]; int n = snprintf(b, sizeof b, "%s", "truncate-me"); printf("snprintf ok n=%d b=[%s]\n", n, b); return 1; }
