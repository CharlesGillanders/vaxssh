/* Which compiler, which target, which sizes. */
#include <stdio.h>
#include <limits.h>
int main(void)
{
#ifdef __DECC_VER
    printf("__DECC_VER=%d\n", __DECC_VER);
#endif
#ifdef __VAX
    printf("__VAX defined\n");
#endif
#ifdef __D_FLOAT
    printf("__D_FLOAT defined\n");
#endif
#ifdef __G_FLOAT
    printf("__G_FLOAT defined\n");
#endif
#ifdef __STDC_VERSION__
    printf("__STDC_VERSION__=%ld\n", (long)__STDC_VERSION__);
#else
    printf("__STDC_VERSION__ not defined\n");
#endif
#ifdef __STDC__
    printf("__STDC__=%d\n", __STDC__);
#endif
#ifdef LLONG_MAX
    printf("LLONG_MAX defined in limits.h\n");
#else
    printf("LLONG_MAX not defined\n");
#endif
#ifdef __INT64
    printf("__INT64 macro defined\n");
#endif
    printf("sizeof char=%d short=%d int=%d long=%d ptr=%d\n",
           (int)sizeof(char), (int)sizeof(short), (int)sizeof(int),
           (int)sizeof(long), (int)sizeof(void *));
    return 1;
}
