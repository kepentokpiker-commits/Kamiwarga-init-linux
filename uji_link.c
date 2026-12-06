// uji_link.c
// Hanya untuk uji link: memastikan shim, pemuat kebijakan, dan libselinux
// upstream tersambung. Kode di dalam if tidak pernah jalan.
#include <stdio.h>

#include <selinux/android.h>

int sepolicy_muat(int paksa_permissive);

int main(int argc, char **argv) {
    (void)argv;
    if (argc > 1000) {
        sepolicy_muat(1);
        selinux_android_set_sehandle(selinux_android_file_context_handle());
        selinux_android_restorecon("/dev/null", 0);
    }
    puts("uji_link: tersambung");
    return 0;
}
