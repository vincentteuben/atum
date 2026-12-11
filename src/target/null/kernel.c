#ifdef ATUM_BURNER_NULL
/* Independent, statically linked acceptance kernel.
 * Deliberately no ATUM header, hardware API or application dependency. */
#include <stdio.h>

int null_kernel(void)
{
    puts("KERNEL / HELLO WORLD");
    return 0;
}
#endif
