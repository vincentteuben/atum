#ifndef ATUM_BURNER_H
#define ATUM_BURNER_H

/* A kernel is an entry point. Its return code belongs to the kernel. */
typedef int (*atum_kernel_entry)(void);

/* Return 1 if called, 0 if the arguments were invalid. */
int atum_burner_boot(atum_kernel_entry entry, int *result);

#endif
