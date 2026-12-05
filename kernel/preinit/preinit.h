#ifndef __KERNMON_H_PREINIT
#define __KERNMON_H_PREINIT

#include <linux/types.h>
#include <asm/ptrace.h>

#ifndef KERNMON_NO_PREINIT
void kernmon_preinit_init(void);
void kernmon_preinit_exit(void);

// Swap the runner in for PID 1's "/system/bin/init selinux_setup" execve.
// Returns true when it issued the syscall itself; the result is in *ret.
bool kernmon_preinit_handle_execve(const char __user **filename_user, const char __user *const __user *argv_user,
                                   int orig_nr, struct pt_regs *regs, long *ret);

// Drop the staged runner if selinux_setup was never seen.
void kernmon_preinit_release(void);

// Whether the runner is built in and not disabled with preinit=0.
bool kernmon_preinit_enabled_param(void);
#else
static inline void kernmon_preinit_init(void)
{
}
static inline void kernmon_preinit_exit(void)
{
}
static inline bool kernmon_preinit_handle_execve(const char __user **filename_user,
                                                 const char __user *const __user *argv_user, int orig_nr,
                                                 struct pt_regs *regs, long *ret)
{
    return false;
}
static inline void kernmon_preinit_release(void)
{
}
static inline bool kernmon_preinit_enabled_param(void)
{
    return false;
}
#endif

#endif // __KERNMON_H_PREINIT
