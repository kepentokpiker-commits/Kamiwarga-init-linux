// compat/selinux/android.h
// Pengganti <selinux/android.h> AOSP untuk libselinux upstream (glibc).
// Nilai flag sama dengan AOSP supaya kode init tidak perlu diubah.
#ifndef COMPAT_SELINUX_ANDROID_H
#define COMPAT_SELINUX_ANDROID_H

#include <sys/types.h>
#include <selinux/label.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SELINUX_ANDROID_RESTORECON_NOCHANGE          1
#define SELINUX_ANDROID_RESTORECON_VERBOSE           2
#define SELINUX_ANDROID_RESTORECON_RECURSE           4
#define SELINUX_ANDROID_RESTORECON_FORCE             8
#define SELINUX_ANDROID_RESTORECON_DATADATA          16
#define SELINUX_ANDROID_RESTORECON_SKIPCE            32
#define SELINUX_ANDROID_RESTORECON_CROSS_FILESYSTEMS 64
#define SELINUX_ANDROID_RESTORECON_SKIP_SEHASH       128

// Membuat handle file_contexts dari semua partisi (di-cache).
extern struct selabel_handle *selinux_android_file_context_handle(void);

// Memberi handle yang sudah ada ke restorecon supaya tidak membuat sendiri.
extern void selinux_android_set_sehandle(const struct selabel_handle *hndl);

extern int selinux_android_restorecon(const char *file, unsigned int flags);

#ifdef __cplusplus
}
#endif

#endif
