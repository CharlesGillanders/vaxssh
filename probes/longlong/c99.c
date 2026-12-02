/* C99 constructs Dropbear uses: mixed declarations, // comments, bool, variadic macros. */
#include <stdio.h>
#define LOG(fmt, ...) printf(fmt, __VA_ARGS__)
int main(void)
{
    int a = 1; // line comment
    a++;
    int b = a * 2;          /* declaration after statement */
    for (int i = 0; i < 2; i++) b++;
    LOG("c99 ok %d %d\n", a, b);
    return 1;
}
