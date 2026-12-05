#ifndef __KERNMON_H_UID_OBSERVER
#define __KERNMON_H_UID_OBSERVER

#include <linux/types.h>
#ifdef CONFIG_KERNMON_DISABLE_MANAGER
static inline void kernmon_throne_tracker_init()
{
}

static inline void kernmon_throne_tracker_exit()
{
}

static inline void track_throne(bool prune_only)
{
    (void)prune_only;
}
#else
void kernmon_throne_tracker_init();

void kernmon_throne_tracker_exit();

void track_throne(bool prune_only);
#endif

#endif
