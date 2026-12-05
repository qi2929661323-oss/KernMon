#ifndef __KERNMON_H_SYSCALL_EVENT_BRIDGE
#define __KERNMON_H_SYSCALL_EVENT_BRIDGE

#include <asm/ptrace.h>

long kernmon_hook_newfstatat(int orig_nr, const struct pt_regs *regs);
long kernmon_hook_faccessat(int orig_nr, const struct pt_regs *regs);
long kernmon_hook_execve(int orig_nr, const struct pt_regs *regs);
long kernmon_hook_execveat(int orig_nr, const struct pt_regs *regs);
long kernmon_hook_setresuid(int orig_nr, const struct pt_regs *regs);

void kernmon_stop_kernmond_execve_hook(void);

#endif // __KERNMON_H_SYSCALL_EVENT_BRIDGE
