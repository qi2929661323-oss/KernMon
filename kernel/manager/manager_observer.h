#ifndef __KERNMON_H_MANAGER_OBSERVER
#define __KERNMON_H_MANAGER_OBSERVER

#ifdef CONFIG_KERNMON_DISABLE_MANAGER
static inline int kernmon_observer_init(void)
{
    return 0;
}

static inline void kernmon_observer_exit(void)
{
}
#else
int kernmon_observer_init(void);
void kernmon_observer_exit(void);
#endif

#endif // __KERNMON_H_MANAGER_OBSERVER
