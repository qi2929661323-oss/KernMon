#ifndef __KERNMON_H_SEPOLICY
#define __KERNMON_H_SEPOLICY

#include <linux/types.h>

#include "ss/policydb.h"

struct selinux_policy *kernmon_dup_sepolicy(struct selinux_policy *old_pol);

void kernmon_destroy_sepolicy(struct selinux_policy *orig);

// Operation on types
bool kernmon_type(struct policydb *db, const char *name, const char *attr);
bool kernmon_attribute(struct policydb *db, const char *name);
bool kernmon_permissive(struct policydb *db, const char *type);
bool kernmon_enforce(struct policydb *db, const char *type);
bool kernmon_typeattribute(struct policydb *db, const char *type, const char *attr);
bool kernmon_exists(struct policydb *db, const char *type);

// Return 1 when the type value is from the initial policy, 0 when it is not, and -1 when metadata is unavailable
int kernmon_type_is_original(struct policydb *db, u32 policy_generation, u32 type_value);
bool kernmon_set_original_types(struct policydb *db, struct policydb *orig_db, u32 policy_generation);
bool kernmon_advance_original_types(struct policydb *db, struct policydb *old_db, u32 old_policy_generation,
                                    u32 policy_generation);

// Access vector rules
bool kernmon_allow(struct policydb *db, const char *src, const char *tgt, const char *cls, const char *perm);
bool kernmon_deny(struct policydb *db, const char *src, const char *tgt, const char *cls, const char *perm);
bool kernmon_auditallow(struct policydb *db, const char *src, const char *tgt, const char *cls, const char *perm);
bool kernmon_dontaudit(struct policydb *db, const char *src, const char *tgt, const char *cls, const char *perm);

// Extended permissions access vector rules
bool kernmon_allowxperm(struct policydb *db, const char *src, const char *tgt, const char *cls, const char *range);
bool kernmon_auditallowxperm(struct policydb *db, const char *src, const char *tgt, const char *cls, const char *range);
bool kernmon_dontauditxperm(struct policydb *db, const char *src, const char *tgt, const char *cls, const char *range);

// Type rules
bool kernmon_type_transition(struct policydb *db, const char *src, const char *tgt, const char *cls, const char *def,
                             const char *obj);
bool kernmon_type_change(struct policydb *db, const char *src, const char *tgt, const char *cls, const char *def);
bool kernmon_type_member(struct policydb *db, const char *src, const char *tgt, const char *cls, const char *def);

// File system labeling
bool kernmon_genfscon(struct policydb *db, const char *fs_name, const char *path, const char *ctx);

#endif
