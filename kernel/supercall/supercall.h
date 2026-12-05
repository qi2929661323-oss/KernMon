#ifndef __KERNMON_H_SUPERCALL
#define __KERNMON_H_SUPERCALL

#include <linux/fs.h>
#include <linux/types.h>
#include <linux/uaccess.h>

// IOCTL handler types
typedef int (*kernmon_ioctl_handler_t)(void __user *arg);
typedef bool (*kernmon_perm_check_t)(void);

// IOCTL command mapping
struct kernmon_ioctl_cmd_map {
    unsigned int cmd;
    const char *name;
    kernmon_ioctl_handler_t handler;
    kernmon_perm_check_t perm_check; // Permission check function
    bool allow_su_session;
};

// Install KernMon fd to current process
int kernmon_install_fd(void);
// Install a KernMon fd that authorizes operations required while starting su.
int kernmon_install_su_fd(void);
bool kernmon_is_su_session_fd(const struct file *filp);

void kernmon_supercalls_init(void);
void kernmon_supercalls_exit(void);
#endif // __KERNMON_H_SUPERCALL
