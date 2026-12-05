#ifndef __KERNMON_H_SELINUX
#define __KERNMON_H_SELINUX

#include <linux/types.h>
#include <linux/version.h>
#include <linux/cred.h>

#define KERNEL_SU_DOMAIN "kernmon"
#define KERNEL_SU_FILE "kernmon_file"

#define KERNEL_SU_CONTEXT "u:r:" KERNEL_SU_DOMAIN ":s0"
#define KERNMON_FILE_CONTEXT "u:object_r:" KERNEL_SU_FILE ":s0"
#define ZYGOTE_CONTEXT "u:r:zygote:s0"
#define INIT_CONTEXT "u:r:init:s0"
#define ADBD_CONTEXT "u:r:adbd:s0"

void setup_selinux(const char *, struct cred *);

void setenforce(bool);

bool getenforce();

void cache_sid(void);

bool is_task_kernmon_domain(const struct cred *cred);

bool is_kernmon_domain();

bool is_zygote(const struct cred *cred);

bool is_init(const struct cred *cred);

bool is_adbd(const struct cred *cred);

void apply_kernmon_rules();

int handle_sepolicy(void __user *user_data, u64 data_len);

void setup_kernmon_cred();

void escape_to_root_for_adb_root();

struct inode;
struct inode_security_struct;
struct inode_security_struct *kernmon_selinux_inode(const struct inode *inode);

struct super_block;
struct superblock_security_struct;
struct superblock_security_struct *kernmon_selinux_superblock(const struct super_block *sb);

#if defined(MODULE) && defined(CONFIG_DEBUG_INFO_BTF)
int __init kernmon_selinux_inode_init(void);
#else
static inline int kernmon_selinux_inode_init(void)
{
    return 0;
}
#endif

#if defined(MODULE) && defined(CONFIG_DEBUG_INFO_BTF) && LINUX_VERSION_CODE >= KERNEL_VERSION(5, 13, 0)
int kernmon_selinux_superblock_init(void);
#else
static inline int kernmon_selinux_superblock_init(void)
{
    return 0;
}
#endif

extern u32 kernmon_file_sid;

#endif
