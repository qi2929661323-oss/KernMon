#ifndef __KERNMON_H_HOOK_MANAGER
#define __KERNMON_H_HOOK_MANAGER

#include <asm/ptrace.h>

// Hook manager initialization and cleanup
void kernmon_syscall_hook_manager_init(void);
void kernmon_syscall_hook_manager_exit(void);

#endif
