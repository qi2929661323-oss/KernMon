#include "linux/compiler.h"
#include "linux/cred.h"
#include "linux/jump_label.h"
#include "linux/printk.h"
#include "selinux/selinux.h"
#include <asm/syscall.h>
#include <linux/fcntl.h>
#include <linux/ptrace.h>
#include <linux/static_key.h>

#include "arch.h"
#include "klog.h" // IWYU pragma: keep
#include "hook/tp_marker.h"
#include "feature/sucompat.h"
#include "hook/setuid_hook.h"
#include "policy/app_profile.h"
#include "runtime/kernmond.h"
#include "sulog/event.h"
#include "hook/syscall_hook.h"
#include "hook/syscall_event_bridge.h"
#include "feature/adb_root.h"
#include "preinit/preinit.h"

static int kernmon_handle_init_mark_tracker(const char __user **filename_user)
{
    char path[64];
    unsigned long addr;
    const char __user *fn;
    long ret;

    if (unlikely(!filename_user))
        return 0;

    addr = untagged_addr((unsigned long)*filename_user);
    fn = (const char __user *)addr;
    ret = strncpy_from_user(path, fn, sizeof(path));
    if (ret < 0)
        return 0;

    path[sizeof(path) - 1] = '\0';
    if (unlikely(strcmp(path, KERNMOND_PATH) == 0)) {
        escape_to_root_for_init();
    } else if (likely(strstr(path, "/app_process") == NULL && strstr(path, "/adbd") == NULL &&
                      strstr(path, "/stub_zygote") == NULL)) {
        kernmon_clear_task_tracepoint_flag_if_needed(current);
    }

    return 0;
}

long __nocfi kernmon_hook_newfstatat(int orig_nr, const struct pt_regs *regs)
{
    if (!kernmon_su_compat_enabled)
        return kernmon_syscall_table[orig_nr](regs);

    return kernmon_handle_stat_sucompat(orig_nr, (struct pt_regs *)regs);
}

long __nocfi kernmon_hook_faccessat(int orig_nr, const struct pt_regs *regs)
{
    if (!kernmon_su_compat_enabled)
        return kernmon_syscall_table[orig_nr](regs);

    return kernmon_handle_faccessat_sucompat(orig_nr, (struct pt_regs *)regs);
}

DEFINE_STATIC_KEY_TRUE(kernmond_execve_key);

void kernmon_stop_kernmond_execve_hook()
{
    static_branch_disable(&kernmond_execve_key);
}

static long __nocfi kernmon_hook_execve_common(int orig_nr, const struct pt_regs *regs, bool execveat)
{
    const char __user **filename_user =
        execveat ? (const char __user **)&PT_REGS_PARM2(regs) : (const char __user **)&PT_REGS_SYSCALL_PARM1(regs);
    const char __user *const __user *argv_user = execveat ? (const char __user *const __user *)PT_REGS_PARM3(regs) :
                                                            (const char __user *const __user *)PT_REGS_PARM2(regs);
    bool current_is_init = is_init(current_cred());
    struct kernmon_sulog_pending_event *pending_root_execve = NULL;
    long ret;

    if (static_branch_unlikely(&kernmond_execve_key)) {
        if (execveat) {
            kernmon_execveat_hook_kernmond(regs);
        } else {
            kernmon_execve_hook_kernmond(regs);
        }
    }

    /*
     * Newer Android releases' init execs selinux_setup with execveat()
     * rather than execve(). Only an AT_EMPTY_PATH exec of an fd has no
     * path for preinit to swap.
     */
    if (unlikely(current->pid == 1) && (!execveat || !(PT_REGS_PARM5(regs) & AT_EMPTY_PATH)) &&
        kernmon_preinit_handle_execve(filename_user, argv_user, orig_nr, (struct pt_regs *)regs, &ret))
        return ret;

    if (current_euid().val == 0)
        pending_root_execve = kernmon_sulog_capture_root_execve(*filename_user, argv_user, GFP_KERNEL);

    if (current->pid != 1 && current_is_init) {
        kernmon_handle_init_mark_tracker(filename_user);
        ret = execveat ? kernmon_adb_root_handle_execveat((struct pt_regs *)regs) :
                         kernmon_adb_root_handle_execve((struct pt_regs *)regs);
        if (ret) {
            pr_err("adb root failed: %ld\n", ret);
        }
    } else if (kernmon_su_compat_enabled) {
        ret = execveat ? kernmon_handle_execveat_sucompat(filename_user, orig_nr, (struct pt_regs *)regs) :
                         kernmon_handle_execve_sucompat(filename_user, orig_nr, (struct pt_regs *)regs);
        kernmon_sulog_emit_pending(pending_root_execve, ret, GFP_KERNEL);
        return ret;
    }

    ret = kernmon_syscall_table[orig_nr](regs);
    kernmon_sulog_emit_pending(pending_root_execve, ret, GFP_KERNEL);
    return ret;
}

long __nocfi kernmon_hook_execve(int orig_nr, const struct pt_regs *regs)
{
    return kernmon_hook_execve_common(orig_nr, regs, false);
}

long __nocfi kernmon_hook_execveat(int orig_nr, const struct pt_regs *regs)
{
    return kernmon_hook_execve_common(orig_nr, regs, true);
}

long __nocfi kernmon_hook_setresuid(int orig_nr, const struct pt_regs *regs)
{
    uid_t old_uid = current_uid().val;
    long ret = kernmon_syscall_table[orig_nr](regs);

    if (ret < 0)
        return ret;

    kernmon_handle_setresuid(old_uid, current_uid().val);
    return ret;
}
