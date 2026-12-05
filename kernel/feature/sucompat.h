#ifndef __KERNMON_H_SUCOMPAT
#define __KERNMON_H_SUCOMPAT
#include <asm/ptrace.h>
#include <linux/types.h>

extern bool kernmon_su_compat_enabled;

void kernmon_sucompat_init(void);
void kernmon_sucompat_exit(void);

// Handler functions exported for hook_manager
long kernmon_handle_faccessat_sucompat(int orig_nr, struct pt_regs *regs);
long kernmon_handle_stat_sucompat(int orig_nr, struct pt_regs *regs);
long kernmon_handle_execve_sucompat(const char __user **filename_user, int orig_nr, struct pt_regs *regs);
long kernmon_handle_execveat_sucompat(const char __user **filename_user, int orig_nr, struct pt_regs *regs);

#endif
