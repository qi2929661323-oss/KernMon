#ifndef __KERNMON_SYMBOL_RESOLVER_H
#define __KERNMON_SYMBOL_RESOLVER_H

#include <linux/types.h>

void *kernmon_resolve_symbol_for_functable_hook(const char *symbol_name);
unsigned long find_kernel_symbol_exact(const char *symbol_name);
int kernmon_lookup_kernel_symbols(const char *const *names, unsigned long *addrs, u32 count);
void kernmon_init_symbol_resolver();

#endif
