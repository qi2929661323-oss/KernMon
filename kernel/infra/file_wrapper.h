#ifndef KERNMON_FILE_WRAPPER_H
#define KERNMON_FILE_WRAPPER_H

#include <linux/file.h>
#include <linux/fs.h>

int kernmon_install_file_wrapper(int fd);
void kernmon_file_wrapper_init(void);

#endif // KERNMON_FILE_WRAPPER_H
