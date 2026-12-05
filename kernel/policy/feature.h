#ifndef __KERNMON_H_FEATURE
#define __KERNMON_H_FEATURE

#include <linux/types.h>
#include "uapi/feature.h" // IWYU pragma: keep

typedef int (*kernmon_feature_get_t)(u64 *value);
typedef int (*kernmon_feature_set_t)(u64 value);

struct kernmon_feature_handler {
    u32 feature_id;
    const char *name;
    kernmon_feature_get_t get_handler;
    kernmon_feature_set_t set_handler;
};

int kernmon_register_feature_handler(const struct kernmon_feature_handler *handler);

int kernmon_unregister_feature_handler(u32 feature_id);

int kernmon_get_feature(u32 feature_id, u64 *value, bool *supported);

int kernmon_set_feature(u32 feature_id, u64 value);

// Whether the feature is forced by the force_feature module param, in which
// case kernmon_set_feature() refuses to change it.
bool kernmon_feature_is_forced(u32 feature_id);

// Apply forced feature values not applied yet. Called at several boot stages
// since some handlers can only succeed late (e.g. selinux_hide needs the
// sepolicy backup).
void kernmon_feature_apply_forced(void);

void kernmon_feature_init(void);

void kernmon_feature_exit(void);

#endif // __KERNMON_H_FEATURE
