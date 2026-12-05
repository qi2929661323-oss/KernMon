#ifndef __KERNMON_H_MANAGER_IDENTITY
#define __KERNMON_H_MANAGER_IDENTITY

#include <linux/cred.h>
#include <linux/types.h>

#define KERNMON_INVALID_APPID -1
#define KERNMON_PER_USER_RANGE 100000

#ifdef CONFIG_KERNMON_DISABLE_MANAGER
static inline bool kernmon_is_manager_appid_valid()
{
    return true;
}

static inline bool is_manager()
{
    return current_uid().val == 0;
}

static inline bool is_uid_manager(uid_t uid)
{
    return uid == 0;
}

static inline uid_t kernmon_get_manager_appid()
{
    return 0;
}

static inline void kernmon_set_manager_appid(uid_t appid)
{
    (void)appid;
}

static inline void kernmon_invalidate_manager_uid()
{
}
#else
extern uid_t kernmon_manager_appid; // DO NOT DIRECT USE

static inline bool kernmon_is_manager_appid_valid()
{
    return kernmon_manager_appid != KERNMON_INVALID_APPID;
}

static inline bool is_manager()
{
    return unlikely(kernmon_manager_appid == current_uid().val % KERNMON_PER_USER_RANGE);
}

static inline bool is_uid_manager(uid_t uid)
{
    return unlikely(kernmon_manager_appid == uid % KERNMON_PER_USER_RANGE);
}

static inline uid_t kernmon_get_manager_appid()
{
    return kernmon_manager_appid;
}

static inline void kernmon_set_manager_appid(uid_t appid)
{
    kernmon_manager_appid = appid;
}

static inline void kernmon_invalidate_manager_uid()
{
    kernmon_manager_appid = KERNMON_INVALID_APPID;
}
#endif

#endif // __KERNMON_H_MANAGER_IDENTITY
