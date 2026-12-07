// compat/tahap_selinux.cpp - tahap tengah: muat kebijakan, restorecon, RunRc, lalu exec /sbin/init
#include <errno.h>
#include <string.h>
#include <unistd.h>

#include <android-base/logging.h>
#include <selinux/android.h>  // compat/selinux/android.h

#include "runrc.h"

extern "C" int sepolicy_muat(int paksa_permissive);

static void RestoreconDev() {
    selinux_android_set_sehandle(selinux_android_file_context_handle());
    if (selinux_android_restorecon("/dev", SELINUX_ANDROID_RESTORECON_RECURSE) != 0)
        PLOG(ERROR) << "restorecon /dev gagal";
}

// Mengembalikan hanya jika execv gagal.
void tahap_selinux(bool permissive) {
    if (sepolicy_muat(permissive ? 1 : 0) != 0) {
        LOG(ERROR) << "sepolicy_muat gagal, lanjut tanpa kebijakan baru";
    }
    RestoreconDev();

    if (!RunRc("/etc/ubuntu-init.rc")) {
        // Pilihan sementara: tetap lanjut supaya Ubuntu naik (tanpa data persisten) dan bisa di-debug.
        LOG(ERROR) << "RunRc gagal, lanjut ke /sbin/init tanpa /data";
    }

    selinux_android_restorecon("/sbin/init", 0);
    execl("/sbin/init", "/sbin/init", nullptr);
    PLOG(FATAL) << "execl /sbin/init gagal";
}
