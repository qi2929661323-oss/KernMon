#ifndef __KERNMON_H_SELINUX_HIDE
#define __KERNMON_H_SELINUX_HIDE

/* 本特性依赖 SELinux 内部符号（mls_* / avtab_* / ebitmap_* / sidtab_*），
 * 这些符号在标准内核里从不 EXPORT_SYMBOL，厂商 GKI 内核更是整体裁剪。
 * LKM 模式下编译进来会在 insmod 阶段报 Unknown symbol 直接加载失败，
 * 所以默认关闭。确认目标内核导出齐全时用 CONFIG_KERNMON_SELINUX_HIDE=y 打开。 */
#ifdef CONFIG_KERNMON_SELINUX_HIDE
void kernmon_selinux_hide_init(void);
void kernmon_selinux_hide_exit(void);
void kernmon_selinux_hide_drop_backup_if_unused(void);
void kernmon_selinux_hide_handle_second_stage(void);
void kernmon_selinux_hide_handle_post_fs_data(void);
#else
static inline void kernmon_selinux_hide_init(void) {}
static inline void kernmon_selinux_hide_exit(void) {}
static inline void kernmon_selinux_hide_drop_backup_if_unused(void) {}
static inline void kernmon_selinux_hide_handle_second_stage(void) {}
static inline void kernmon_selinux_hide_handle_post_fs_data(void) {}
#endif

#endif
