#include <linux/export.h>
#include <linux/cred.h>
#include <linux/fs.h>
#include <linux/kobject.h>
#include <linux/module.h>
#include <linux/rcupdate.h>
#include <linux/sched.h>
#include <linux/workqueue.h>
#include <linux/moduleparam.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/security.h>
#include <linux/xattr.h>

#include "policy/allowlist.h"
#include "policy/app_profile.h"
#include "policy/feature.h"
#include "klog.h" // IWYU pragma: keep
#include "manager/manager_observer.h"
#include "manager/throne_tracker.h"
#include "manager/manager_identity.h"
#include "hook/syscall_event_bridge.h"
#include "hook/syscall_hook_manager.h"
#include "hook/lsm_hook.h"
#include "runtime/kernmond.h"
#include "runtime/kernmond_boot.h"
#include "feature/sulog.h"
#include "supercall/supercall.h"
#include "kernmon.h"
#include "infra/file_wrapper.h"
#include "selinux/selinux.h"
#include "hook/syscall_hook.h"
#include "feature/adb_root.h"
#include "feature/selinux_hide.h"
#include "feature/module_blacklist.h"
#include "feature/shell_su_adb_only.h"
#include "infra/symbol_resolver.h"
#include "preinit/preinit.h"

#if defined(__x86_64__) && !defined(CONFIG_KERNMON_X86_PATCH_SYSCALL_DISPATCHER)
#include <asm/cpufeature.h>
#include <linux/version.h>
#ifndef X86_FEATURE_INDIRECT_SAFE
#error "FATAL: Your kernel is missing the indirect syscall bypass patches!"
#endif
#endif

// workaround for A12-5.10 kernel
// Some third-party kernel (e.g. linegaeOS) uses wrong toolchain, which supports
// CC_HAVE_STACKPROTECTOR_SYSREG while gki's toolchain doesn't.
// Therefore, kernmon lkm, which uses gki toolchain, requires this __stack_chk_guard,
// while those third-party kernel can't provide.
// Thus, we manually provide it instead of using kernel's
#if defined(CONFIG_STACKPROTECTOR) &&                                                                                  \
    (defined(CONFIG_ARM64) && defined(MODULE) && !defined(CONFIG_STACKPROTECTOR_PER_TASK))
#include <linux/stackprotector.h>
#include <linux/random.h>
unsigned long __stack_chk_guard __ro_after_init __attribute__((visibility("hidden")));

__attribute__((no_stack_protector)) void __init kernmon_setup_stack_chk_guard()
{
    unsigned long canary;

    /* Try to get a semi random initial value. */
    get_random_bytes(&canary, sizeof(canary));
    canary ^= LINUX_VERSION_CODE;
    canary &= CANARY_MASK;
    __stack_chk_guard = canary;
}

__attribute__((naked)) int __init kernmon_init_early(void)
{
    asm("mov x19, x30;\n"
        "bl kernmon_setup_stack_chk_guard;\n"
        "mov x30, x19;\n"
        "b kernmon_init;\n");
}
#define NEED_OWN_STACKPROTECTOR 1
#else
#define NEED_OWN_STACKPROTECTOR 0
#endif

struct cred *kernmon_cred;
bool kernmon_late_loaded;

#ifdef CONFIG_KERNMON_DEBUG
bool allow_shell = true;
#else
bool allow_shell = false;
#endif
module_param(allow_shell, bool, 0);

bool kernmon_no_custom_rc = false;
module_param_named(norc, kernmon_no_custom_rc, bool, 0);

#ifdef MODULE
bool kernmon_bundled = false;
module_param_named(bundled, kernmon_bundled, bool, 0);
#endif

// Diagnostic state node for bringup: /proc/kernmon_state
static int kernmon_state_show(struct seq_file *m, void *v)
{
    long pkg_err = 0;
    bool cred_ok = kernmon_cred != NULL;

    // Before /data is mounted this scan just fails to open packages.list and
    // costs nothing. After it is mounted, the first reader crowns the manager,
    // which is what makes is_uid_manager() true and lets the setresuid hook
    // install the driver fd. Early boot has no other trigger on the LKM path.
    if (!kernmon_is_manager_appid_valid())
        track_throne(false);

    // Probe with the same credential the tracker uses, so a failed crown
    // reports its errno instead of silently leaving the appid at -1.
    if (!kernmon_is_manager_appid_valid() && cred_ok) {
        const struct cred *old = override_creds(kernmon_cred);
        struct file *probe = filp_open("/data/system/packages.list", O_RDONLY, 0);
        pkg_err = IS_ERR(probe) ? PTR_ERR(probe) : 0;
        if (!IS_ERR(probe))
            filp_close(probe, NULL);
        revert_creds(old);

        // -EACCES means the kernmon domain has no policy yet. Apply the rules
        // and retry once; bounded, so a broken policy cannot spin here.
        if (pkg_err == -EACCES) {
            static int reapply;

            if (reapply < 4) {
                reapply++;
                apply_kernmon_rules();
                track_throne(false);
            }
        }
    } else if (!cred_ok) {
        pkg_err = 1;
    }

    seq_printf(m, "late_loaded=%d\n", kernmon_late_loaded);
    seq_printf(m, "sys_call_table=0x%lx\n", (unsigned long)kernmon_syscall_table);
    seq_printf(m, "dispatcher_nr=%d\n", kernmon_dispatcher_nr);
    seq_printf(m, "boot_completed=%d\n", kernmon_boot_completed);
    seq_printf(m, "module_mounted=%d\n", kernmon_module_mounted);
    seq_printf(m, "cred_ok=%d\n", cred_ok);
    seq_printf(m, "pkg_err=%ld\n", pkg_err);
    seq_printf(m, "manager_appid=%d\n", kernmon_get_manager_appid());
    seq_printf(m, "package=%s\n", KERNMON_PACKAGE_NAME);
    seq_printf(m, "version=%d\n", KERNEL_SU_VERSION);
    return 0;
}

static int kernmon_state_open(struct inode *inode, struct file *file)
{
    return single_open(file, kernmon_state_show, NULL);
}

static const struct proc_ops kernmon_state_fops = {
    .proc_open = kernmon_state_open,
    .proc_read = seq_read,
    .proc_lseek = seq_lseek,
    .proc_release = single_release,
};

static int kernmon_state_param_get(char *buffer, const struct kernel_param *kp)
{
    return scnprintf(buffer, PAGE_SIZE,
                     "late_loaded=%d\n"
                     "sys_call_table=0x%lx\n"
                     "dispatcher_nr=%d\n"
                     "version=%d\n",
                     kernmon_late_loaded, (unsigned long)kernmon_syscall_table, kernmon_dispatcher_nr,
                     KERNEL_SU_VERSION);
}

static const struct kernel_param_ops kernmon_state_param_ops = {
    .get = kernmon_state_param_get,
};

module_param_cb(kernmon_state, &kernmon_state_param_ops, NULL, 0444);
MODULE_PARM_DESC(kernmon_state, "KernMon bringup state");

static void kernmon_fix_state_label(void)
{
    struct file *f;
    static const char ctx[] = "u:object_r:proc:s0";

    f = filp_open("/proc/kernmon_state", O_RDONLY | O_CLOEXEC, 0);
    if (IS_ERR(f)) {
        pr_warn("kernmon_state: open failed %ld\n", PTR_ERR(f));
        return;
    }
    if (security_inode_setsecurity(file_inode(f), XATTR_NAME_SELINUX, ctx, sizeof(ctx) - 1, 0))
        pr_warn("kernmon_state: setsecurity failed\n");
    else
        pr_info("kernmon_state: label set to proc\n");
    filp_close(f, NULL);
}

static void kernmon_create_state_node(void)
{
    if (proc_create("kernmon_state", 0444, NULL, &kernmon_state_fops)) {
        pr_info("kernmon_state node created\n");
        kernmon_fix_state_label();
    } else {
        pr_err("failed to create kernmon_state node\n");
    }
}

int __init kernmon_init(void)
{
    int ret;

    pr_info("welcome to KernMon version " __stringify(KERNEL_SU_VERSION) ", package name " KERNMON_PACKAGE_NAME "\n");
#if defined(__x86_64__) && !defined(CONFIG_KERNMON_X86_PATCH_SYSCALL_DISPATCHER)
    // If the kernel has the hardening patch, X86_FEATURE_INDIRECT_SAFE must be set
    if (!boot_cpu_has(X86_FEATURE_INDIRECT_SAFE)) {
        pr_alert("*************************************************************");
        pr_alert("**     NOTICE NOTICE NOTICE NOTICE NOTICE NOTICE NOTICE    **");
        pr_alert("**                                                         **");
        pr_alert("**        X86_FEATURE_INDIRECT_SAFE is not enabled!        **");
        pr_alert("**      KernMon will abort initialization to prevent      **");
        pr_alert("**                     kernel panic.                       **");
        pr_alert("**                                                         **");
        pr_alert("**     NOTICE NOTICE NOTICE NOTICE NOTICE NOTICE NOTICE    **");
        pr_alert("*************************************************************");
        return -ENOSYS;
    }
#endif

#ifdef MODULE
    kernmon_late_loaded = (current->pid != 1);
#else
    kernmon_late_loaded = false;
#endif

#ifdef CONFIG_KERNMON_DEBUG
    pr_alert("*************************************************************");
    pr_alert("**     NOTICE NOTICE NOTICE NOTICE NOTICE NOTICE NOTICE    **");
    pr_alert("**                                                         **");
    pr_alert("**         You are running KernMon in DEBUG mode          **");
    pr_alert("**                                                         **");
    pr_alert("**     NOTICE NOTICE NOTICE NOTICE NOTICE NOTICE NOTICE    **");
    pr_alert("*************************************************************");
#endif
    if (allow_shell) {
        pr_alert("shell is allowed at init!");
    }

    kernmon_cred = prepare_creds();
    if (!kernmon_cred) {
        pr_err("prepare cred failed!\n");
        return -ENOSYS;
    }

    pr_info("initializing symbol resolver\n");
    kernmon_init_symbol_resolver();

    ret = kernmon_selinux_inode_init();
    if (ret) {
        pr_warn("selinux inode init failed (%d), continuing without selinux offset\n", ret);
    }

    kernmon_syscall_hook_init();

    // Block modules early, before vendor modules are loaded in second stage.
    kernmon_module_blacklist_init();

    kernmon_feature_init();
    kernmon_sulog_init();
    kernmon_adb_root_init();
    kernmon_lsm_hook_init();
    kernmon_selinux_hide_init();
    kernmon_shell_su_adb_only_init();

    kernmon_supercalls_init();
    kernmon_app_profile_init();

    if (kernmon_late_loaded) {
        pr_info("late load mode, skipping kprobe hooks\n");

        apply_kernmon_rules();
        cache_sid();
        setup_kernmon_cred();

        // Grant current process (kernmond late-load) root
        // with KERNMON SELinux domain before enforcing SELinux, so it
        // can continue to access /data/app etc. after enforcement.
        escape_to_root_for_init();

        kernmon_allowlist_init();
        kernmon_load_allow_list();

        kernmon_stop_kernmond_execve_hook();
        kernmon_syscall_hook_manager_init();

        kernmon_throne_tracker_init();
        kernmon_observer_init();
        kernmon_file_wrapper_init();

        kernmon_boot_completed = true;
        track_throne(false);

        kernmon_feature_apply_forced();

        if (!getenforce()) {
            pr_info("Permissive SELinux, enforcing\n");
            setenforce(true);
        }

    } else {
        // Nothing else on this path applies the sepolicy rules: they are
        // expected from the `init second_stage` execve hook, and when that hook
        // does not fire the kernmon domain never gets created at all. Every
        // kernmon_cred operation is then denied, including the packages.list
        // scan that crowns the manager. Apply them here as well.
        apply_kernmon_rules();

        kernmon_syscall_hook_manager_init();

        kernmon_allowlist_init();

        kernmon_throne_tracker_init();

        kernmon_kernmond_init();

        kernmon_preinit_init();

        kernmon_file_wrapper_init();
    }

#ifdef MODULE
#ifndef CONFIG_KERNMON_DEBUG
    kobject_del(&THIS_MODULE->mkobj.kobj);
#endif
#endif

    kernmon_create_state_node();

    return 0;
}

void __exit kernmon_exit(void)
{
    // Phase 1: Stop all hooks first to prevent new callbacks
    kernmon_syscall_hook_manager_exit();

    kernmon_supercalls_exit();

    if (!kernmon_late_loaded) {
        kernmon_kernmond_exit();
        kernmon_preinit_exit();
    }

    // Wait for any in-flight RCU readers (e.g. handler traversing allow_list)
    synchronize_rcu();

    // Phase 2: Now safe to release data structures
    kernmon_observer_exit();

    kernmon_throne_tracker_exit();

    kernmon_allowlist_exit();

    kernmon_shell_su_adb_only_exit();
    kernmon_selinux_hide_exit();
    kernmon_lsm_hook_exit();
    kernmon_adb_root_exit();
    kernmon_sulog_exit();
    kernmon_feature_exit();
    kernmon_module_blacklist_exit();

    put_cred(kernmon_cred);
}

#if NEED_OWN_STACKPROTECTOR
module_init(kernmon_init_early);
#else
module_init(kernmon_init);
#endif
module_exit(kernmon_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("weishu");
MODULE_DESCRIPTION("Android KernMon");
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 13, 0)
MODULE_IMPORT_NS("VFS_internal_I_am_really_a_filesystem_and_am_NOT_a_driver");
MODULE_IMPORT_NS("ANDROID_GKI_VFS_internal_I_am_really_a_filesystem_and_am_NOT_a_driver");
#else
MODULE_IMPORT_NS(VFS_internal_I_am_really_a_filesystem_and_am_NOT_a_driver);
#endif
