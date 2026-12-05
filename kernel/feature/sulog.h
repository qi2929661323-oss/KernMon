#ifndef __KERNMON_H_SULOG
#define __KERNMON_H_SULOG

#include <linux/types.h>

bool kernmon_sulog_is_enabled(void);
void kernmon_sulog_init(void);
void kernmon_sulog_exit(void);

#endif
