#ifndef __KERNMON_H_SELINUX_HIDE
#define __KERNMON_H_SELINUX_HIDE

void kernmon_selinux_hide_init();
void kernmon_selinux_hide_exit();
void kernmon_selinux_hide_drop_backup_if_unused();
void kernmon_selinux_hide_handle_second_stage();
void kernmon_selinux_hide_handle_post_fs_data();

#endif
