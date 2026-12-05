#ifndef __KERNMON_H_KERNMOND_BOOT
#define __KERNMON_H_KERNMOND_BOOT

#include <linux/types.h>

void on_post_fs_data(void);
void on_module_mounted(void);
void on_boot_completed(void);

bool kernmon_is_safe_mode(void);

int nuke_ext4_sysfs(const char *mnt);

extern bool kernmon_module_mounted;
extern bool kernmon_boot_completed;

#endif // __KERNMON_H_KERNMOND_BOOT
