#include <linux/anon_inodes.h>
#include <linux/err.h>
#include <linux/fdtable.h>
#include <linux/file.h>
#include <linux/fs.h>
#include <linux/mutex.h>
#include <linux/poll.h>
#include <linux/sched.h>

#include "infra/event_queue.h"
#include "klog.h" // IWYU pragma: keep
#include "sulog/event.h"

static DEFINE_MUTEX(kernmon_sulog_fd_lock);
static bool kernmon_sulog_fd_active;

static ssize_t kernmon_sulog_read(struct file *file, char __user *buf, size_t count, loff_t *ppos)
{
    return kernmon_event_queue_read(kernmon_sulog_get_queue(), buf, count, file->f_flags);
}

static __poll_t kernmon_sulog_poll(struct file *file, poll_table *wait)
{
    return kernmon_event_queue_poll(kernmon_sulog_get_queue(), file, wait);
}

static int kernmon_sulog_release(struct inode *inode, struct file *file)
{
    mutex_lock(&kernmon_sulog_fd_lock);
    kernmon_sulog_fd_active = false;
    mutex_unlock(&kernmon_sulog_fd_lock);

    pr_info("sulog: fd released\n");
    return 0;
}

static const struct file_operations kernmon_sulog_fops = {
    .owner = THIS_MODULE,
    .read = kernmon_sulog_read,
    .poll = kernmon_sulog_poll,
    .release = kernmon_sulog_release,
    .llseek = noop_llseek,
};

int kernmon_install_sulog_fd(void)
{
    struct file *filp;
    int fd;

    mutex_lock(&kernmon_sulog_fd_lock);

    if (kernmon_sulog_fd_active) {
        fd = -EBUSY;
        goto out_unlock;
    }

    if (READ_ONCE(kernmon_sulog_get_queue()->closed)) {
        fd = -EPIPE;
        goto out_unlock;
    }

    fd = get_unused_fd_flags(O_CLOEXEC);
    if (fd < 0)
        goto out_unlock;

    filp = anon_inode_getfile("[kernmon_sulog]", &kernmon_sulog_fops, NULL, O_RDONLY | O_CLOEXEC);
    if (IS_ERR(filp)) {
        put_unused_fd(fd);
        fd = PTR_ERR(filp);
        goto out_unlock;
    }

    kernmon_sulog_fd_active = true;
    fd_install(fd, filp);
    pr_info("sulog: fd installed %d for pid %d\n", fd, current->pid);

out_unlock:
    mutex_unlock(&kernmon_sulog_fd_lock);
    return fd;
}

void __init kernmon_sulog_fd_init(void)
{
    mutex_lock(&kernmon_sulog_fd_lock);
    kernmon_sulog_fd_active = false;
    mutex_unlock(&kernmon_sulog_fd_lock);
}

void __exit kernmon_sulog_fd_exit(void)
{
    mutex_lock(&kernmon_sulog_fd_lock);
    kernmon_sulog_fd_active = false;
    mutex_unlock(&kernmon_sulog_fd_lock);

    kernmon_event_queue_close(kernmon_sulog_get_queue());
}
