// compat/selinux_android_shim.c
// Shim selinux_android_* di atas libselinux upstream.
// Dasar: external/selinux/libselinux/src/android/android_seapp.c
//        dan android_device.c (AOSP 16).
//
// Bangun dengan: -I compat (sebelum include libselinux upstream).

#define _GNU_SOURCE
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <selinux/label.h>
#include <selinux/restorecon.h>
#include <selinux/selinux.h>

#include <selinux/android.h>

#define MAKS_JALUR 5

// Untuk tiap partisi dipakai jalur pertama yang ada (urutan sama dengan AOSP).
static const char *const FILE_CONTEXTS[MAKS_JALUR][2] = {
    {"/system/etc/selinux/plat_file_contexts", "/plat_file_contexts"},
    {"/system_ext/etc/selinux/system_ext_file_contexts", "/system_ext_file_contexts"},
    {"/product/etc/selinux/product_file_contexts", "/product_file_contexts"},
    {"/vendor/etc/selinux/vendor_file_contexts", "/vendor_file_contexts"},
    {"/odm/etc/selinux/odm_file_contexts", "/odm_file_contexts"},
};

static pthread_once_t sekali = PTHREAD_ONCE_INIT;
static pthread_mutex_t kunci = PTHREAD_MUTEX_INITIALIZER;
static struct selabel_handle *handle_cache;
static int handle_terpasang;

static void buat_handle(void) {
    // MAKS_JALUR jalur + BASEONLY + DIGEST
    struct selinux_opt opts[MAKS_JALUR + 2];
    unsigned n = 0;

    for (int i = 0; i < MAKS_JALUR; i++) {
        for (int j = 0; j < 2; j++) {
            if (access(FILE_CONTEXTS[i][j], R_OK) == 0) {
                opts[n].type = SELABEL_OPT_PATH;
                opts[n].value = FILE_CONTEXTS[i][j];
                n++;
                break;
            }
        }
    }
    if (n == 0) {
        fprintf(stderr, "selinux_android: tidak ada berkas file_contexts\n");
        return;
    }

    // Sama seperti AOSP: jangan baca varian .local dan .homedirs.
    opts[n].type = SELABEL_OPT_BASEONLY;
    opts[n].value = (const char *)1;
    n++;

    // Khusus upstream: aktifkan digest supaya restorecon rekursif bisa
    // melewati pohon yang sudah berlabel benar.
    opts[n].type = SELABEL_OPT_DIGEST;
    opts[n].value = (const char *)1;
    n++;

    handle_cache = selabel_open(SELABEL_CTX_FILE, opts, n);
    if (!handle_cache) {
        fprintf(stderr, "selinux_android: selabel_open gagal: %s\n", strerror(errno));
    }
}

struct selabel_handle *selinux_android_file_context_handle(void) {
    pthread_once(&sekali, buat_handle);
    return handle_cache;
}

void selinux_android_set_sehandle(const struct selabel_handle *hndl) {
    pthread_mutex_lock(&kunci);
    selinux_restorecon_set_sehandle((struct selabel_handle *)hndl);
    handle_terpasang = (hndl != NULL);
    pthread_mutex_unlock(&kunci);
}

// Flag Android -> flag upstream. DATADATA dan SKIPCE (khusus aplikasi) dibuang.
static unsigned int petakan_flag(unsigned int a) {
    unsigned int u = 0;

    if (a & SELINUX_ANDROID_RESTORECON_NOCHANGE)
        u |= SELINUX_RESTORECON_NOCHANGE;
    if (a & SELINUX_ANDROID_RESTORECON_VERBOSE)
        u |= SELINUX_RESTORECON_VERBOSE;
    if (a & SELINUX_ANDROID_RESTORECON_RECURSE)
        u |= SELINUX_RESTORECON_RECURSE;
    if (a & SELINUX_ANDROID_RESTORECON_FORCE)
        u |= SELINUX_RESTORECON_IGNORE_DIGEST;
    if (a & SELINUX_ANDROID_RESTORECON_SKIP_SEHASH)
        u |= SELINUX_RESTORECON_SKIP_DIGEST;

    // AOSP: tanpa CROSS_FILESYSTEMS pencarian tidak melintasi filesystem lain.
    if (!(a & SELINUX_ANDROID_RESTORECON_CROSS_FILESYSTEMS))
        u |= SELINUX_RESTORECON_XDEV;

    return u;
}

int selinux_android_restorecon(const char *file, unsigned int flags) {
    pthread_mutex_lock(&kunci);
    if (!handle_terpasang) {
        struct selabel_handle *h = selinux_android_file_context_handle();
        if (h) {
            selinux_restorecon_set_sehandle(h);
            handle_terpasang = 1;
        }
    }
    int ok = handle_terpasang;
    pthread_mutex_unlock(&kunci);

    if (!ok) {
        errno = ENOENT;
        return -1;
    }
    return selinux_restorecon(file, petakan_flag(flags));
}
