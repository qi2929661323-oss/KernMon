#ifndef __KERNMON_H_SULOG_EVENT
#define __KERNMON_H_SULOG_EVENT

#include <linux/compiler_types.h>
#include <linux/gfp.h>
#include <linux/types.h>
#include "uapi/sulog.h" // IWYU pragma: keep

struct kernmon_event_queue;
struct kernmon_sulog_pending_event;

int kernmon_sulog_events_init(void);
void kernmon_sulog_events_exit(void);

struct kernmon_sulog_pending_event *kernmon_sulog_capture_root_execve(const char __user *filename_user,
                                                                      const char __user *const __user *argv_user,
                                                                      gfp_t gfp);
struct kernmon_sulog_pending_event *
kernmon_sulog_capture_sucompat(const char __user *filename_user, const char __user *const __user *argv_user, gfp_t gfp);
void kernmon_sulog_emit_pending(struct kernmon_sulog_pending_event *pending, int retval, gfp_t gfp);
int kernmon_sulog_emit_grant_root(int retval, __u32 uid, __u32 euid, gfp_t gfp);

struct kernmon_event_queue *kernmon_sulog_get_queue(void);

#endif
