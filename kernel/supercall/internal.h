#ifndef __KERNMON_H_SUPERCALL_INTERNAL
#define __KERNMON_H_SUPERCALL_INTERNAL

#include <linux/fs.h>
#include <linux/types.h>
#include <linux/uaccess.h>

bool only_manager(void);
bool only_root(void);
bool require_load_policy_perm(void);
bool manager_or_root(void);
bool always_allow(void);
bool allowed_for_su(void);

long kernmon_supercall_handle_ioctl(const struct file *filp, unsigned int cmd, void __user *argp);
void kernmon_supercall_dump_commands(void);
void kernmon_supercall_cleanup_state(void);

#endif // __KERNMON_H_SUPERCALL_INTERNAL
