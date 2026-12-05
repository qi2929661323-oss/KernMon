/* SPDX-License-Identifier: GPL-2.0-only WITH Linux-syscall-note */
#ifndef __KERNMON_UAPI_FEATURE_H
#define __KERNMON_UAPI_FEATURE_H

enum kernmon_feature_id {
    KERNMON_FEATURE_SU_COMPAT = 0,
    KERNMON_FEATURE_KERNEL_UMOUNT = 1,
    KERNMON_FEATURE_SULOG = 2,
    KERNMON_FEATURE_ADB_ROOT = 3,
    KERNMON_FEATURE_SELINUX_HIDE = 4,
    // 5 was webview_zygote_umount (v3.3.0), keep it unused so stale configs don't apply
    KERNMON_FEATURE_SHELL_SU_ADB_ONLY = 6,

    KERNMON_FEATURE_MAX
};

#endif
