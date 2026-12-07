// compat/bionic_compat.h
// Di-include paksa (-include) saat mengompilasi sumber AOSP terhadap glibc.
// Bionic men-include banyak header secara transitif; glibc tidak. Header ini
// menyediakan yang biasanya hilang. Tambahkan di sini bila survei menemukan yang lain.
#ifndef COMPAT_BIONIC_COMPAT_H
#define COMPAT_BIONIC_COMPAT_H

#ifndef __ASSEMBLER__
#include <errno.h>
#include <fcntl.h>
#include <grp.h>
#include <limits.h>
#include <signal.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/reboot.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/xattr.h>
#include <linux/reboot.h>
#include <android/api-level.h>
#include <linux/magic.h>

// Bionic menurunkan ini dari <linux/xattr.h>; di glibc cukup mendefinisikan sendiri
// supaya tidak bentrok dengan XATTR_CREATE/XATTR_REPLACE milik <sys/xattr.h>.
#ifndef XATTR_NAME_SELINUX
#define XATTR_NAME_SELINUX "security.selinux"
#endif

#ifdef __cplusplus
#include <algorithm>
#include <cstring>
#include <cmath>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#endif

#endif  // __ASSEMBLER__
#endif
