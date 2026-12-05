#ifndef __KERNMON_H_KERNMOND
#define __KERNMON_H_KERNMOND

#include <asm/syscall.h>

#define KERNMOND_PATH "/data/adb/kernmond"

void kernmon_kernmond_init();
void kernmon_kernmond_exit();

void kernmon_execve_hook_kernmond(const struct pt_regs *regs);
void kernmon_execveat_hook_kernmond(const struct pt_regs *regs);
void kernmon_stop_input_hook_runtime(void);

#endif
