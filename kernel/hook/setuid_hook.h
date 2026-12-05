#ifndef __KERNMON_H_KERNMON_CORE
#define __KERNMON_H_KERNMON_CORE

#include <linux/init.h>
#include <linux/types.h>

void kernmon_setuid_hook_init(void);
void kernmon_setuid_hook_exit(void);

// Handler functions for hook_manager
int kernmon_handle_setresuid(uid_t old_uid, uid_t new_uid);

#endif
