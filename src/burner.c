#include "burner.h"

int atum_burner_boot(atum_kernel_entry entry, int *result)
{
    if (!entry || !result) return 0;
    *result = entry();
    return 1;
}
