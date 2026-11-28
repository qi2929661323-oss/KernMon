#ifndef __KSU_H_SELINUX_HIDE
#define __KSU_H_SELINUX_HIDE

/*
 * selinux_hide 直接引用 SELinux 内部符号（sidtab_* / mls_* / ebitmap_* /
 * cond_compute_av / security_bounded_transition / cap_capable / audit_log_* /
 * init_user_ns / current_is_single_threaded）。这些符号在标准 GKI 内核里
 * 有导出，但定制内核往往只在内核内部使用、没有 EXPORT_SYMBOL，模块无法链接。
 *
 * 定义 KSU_NO_SELINUX_HIDE 后本功能整体编译为空实现，模块可以在这种内核上
 * 正常加载，代价是不再隐藏 SELinux 相关痕迹。
 */
#ifdef KSU_NO_SELINUX_HIDE

static inline void ksu_selinux_hide_init(void) {}
static inline void ksu_selinux_hide_exit(void) {}
static inline void ksu_selinux_hide_drop_backup_if_unused(void) {}
static inline void ksu_selinux_hide_handle_second_stage(void) {}
static inline void ksu_selinux_hide_handle_post_fs_data(void) {}

#else

void ksu_selinux_hide_init(void);
void ksu_selinux_hide_exit(void);
void ksu_selinux_hide_drop_backup_if_unused(void);
void ksu_selinux_hide_handle_second_stage(void);
void ksu_selinux_hide_handle_post_fs_data(void);

#endif /* KSU_NO_SELINUX_HIDE */

#endif
