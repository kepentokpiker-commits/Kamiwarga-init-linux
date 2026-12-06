// compat/bionic_compat.h
// Di-include paksa (-include) saat mengompilasi sumber AOSP terhadap glibc.
// Bionic men-include banyak header secara transitif; glibc tidak. Header ini
// menyediakan yang biasanya hilang. Tambahkan di sini bila survei menemukan yang lain.
#ifndef COMPAT_BIONIC_COMPAT_H
#define COMPAT_BIONIC_COMPAT_H

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/reboot.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <linux/reboot.h>

#ifdef __cplusplus
#include <algorithm>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#endif

#endif
