#ifndef __KERNMON_H_SHELL_SU_ADB_ONLY
#define __KERNMON_H_SHELL_SU_ADB_ONLY

#include <linux/types.h>

// Extra check for current running as shell, it never grants root by itself:
// shell still has to be allowed by the allowlist. Always true when the feature
// is disabled; otherwise current must descend from adbd or a kernmon domain process.
bool kernmon_shell_su_allowed_for_current(void);

void kernmon_shell_su_adb_only_init(void);

void kernmon_shell_su_adb_only_exit(void);

#endif
