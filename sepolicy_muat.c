// sepolicy_muat.c
// Kompilasi CIL Android dengan /system/bin/secilc, lalu muat ke kernel.
// Untuk init berbasis glibc, dibangun dengan libselinux upstream.
//
// Dipanggil setelah /dev, /sys, /system, /system_ext, /product, /vendor ter-mount.
//   sepolicy_muat(0)  -> enforcing
//   sepolicy_muat(1)  -> permissive (security_setenforce(0))
//
// Mode uji (bukan PID 1): bangun dengan -DSEPOLICY_UJI. Hanya mengompilasi
// ke berkas dan tidak menyentuh kernel.

#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#ifndef SEPOLICY_UJI
#include <selinux/selinux.h>
#include <sys/mount.h>
#endif

#define SELINUXFS "/sys/fs/selinux"
#define SECILC "/system/bin/secilc"
#define MAKS_ARG 40

static int ada(const char *p) {
    return access(p, R_OK) == 0;
}

static int baca_baris(const char *path, char *buf, size_t n) {
    FILE *f = fopen(path, "re");
    if (!f) return -1;
    if (!fgets(buf, (int)n, f)) {
        fclose(f);
        return -1;
    }
    fclose(f);
    buf[strcspn(buf, " \t\r\n")] = '\0';
    return buf[0] ? 0 : -1;
}

static int versi_kernel(void) {
    char b[32];
    if (baca_baris(SELINUXFS "/policyvers", b, sizeof(b)) != 0) return 33;
    int v = atoi(b);
    return v > 0 ? v : 33;
}

#define TAMBAH_JIKA_ADA(fmt, ...)                                          \
    do {                                                                   \
        snprintf(dinamis[d], sizeof(dinamis[d]), fmt, ##__VA_ARGS__);      \
        if (ada(dinamis[d])) argv[n++] = dinamis[d++];                     \
    } while (0)

// Jalankan secilc dengan argumen yang sama seperti selinux.cpp Android.
static int kompilasi(const char *keluar) {
    char vers[32];
    if (baca_baris("/vendor/etc/selinux/plat_sepolicy_vers.txt", vers, sizeof(vers)) != 0) {
        fprintf(stderr, "sepolicy: tidak bisa membaca plat_sepolicy_vers.txt\n");
        return -1;
    }
    char pol[16];
    snprintf(pol, sizeof(pol), "%d", versi_kernel());

    const char *argv[MAKS_ARG];
    char dinamis[16][192];
    int n = 0, d = 0;

    argv[n++] = SECILC;
    argv[n++] = "/system/etc/selinux/plat_sepolicy.cil";
    argv[n++] = "-m";
    argv[n++] = "-M";
    argv[n++] = "true";
    argv[n++] = "-G";
    argv[n++] = "-N";
    argv[n++] = "-c";
    argv[n++] = pol;

    TAMBAH_JIKA_ADA("/system/etc/selinux/mapping/%s.cil", vers);
    TAMBAH_JIKA_ADA("/system/etc/selinux/mapping/%s.compat.cil", vers);
    TAMBAH_JIKA_ADA("/system_ext/etc/selinux/system_ext_sepolicy.cil");
    TAMBAH_JIKA_ADA("/system_ext/etc/selinux/mapping/%s.cil", vers);
    TAMBAH_JIKA_ADA("/system_ext/etc/selinux/mapping/%s.compat.cil", vers);
    TAMBAH_JIKA_ADA("/product/etc/selinux/product_sepolicy.cil");
    TAMBAH_JIKA_ADA("/product/etc/selinux/mapping/%s.cil", vers);
    TAMBAH_JIKA_ADA("/vendor/etc/selinux/plat_pub_versioned.cil");
    TAMBAH_JIKA_ADA("/vendor/etc/selinux/vendor_sepolicy.cil");
    TAMBAH_JIKA_ADA("/odm/etc/selinux/odm_sepolicy.cil");
    // Catatan: berkas genfs (plat_sepolicy_genfs_*.cil) belum ditambahkan.
    // Android memilihnya dari versi label genfs vendor; untuk vendor 31.0 dilewati.

    argv[n++] = "-o";
    argv[n++] = keluar;
    argv[n++] = "-f";
    argv[n++] = "/sys/fs/selinux/null";
    argv[n] = NULL;

    pid_t pid = fork();
    if (pid < 0) {
        fprintf(stderr, "sepolicy: fork gagal: %s\n", strerror(errno));
        return -1;
    }
    if (pid == 0) {
        execv(SECILC, (char *const *)argv);
        _exit(127);
    }
    int st = 0;
    while (waitpid(pid, &st, 0) < 0) {
        if (errno != EINTR) return -1;
    }
    if (!WIFEXITED(st) || WEXITSTATUS(st) != 0) {
        fprintf(stderr, "sepolicy: secilc gagal (status 0x%x)\n", st);
        return -1;
    }
    return 0;
}

#ifndef SEPOLICY_UJI

static int pasang_selinuxfs(void) {
    if (!ada(SELINUXFS "/enforce")) {
        if (mount("selinuxfs", SELINUXFS, "selinuxfs", 0, NULL) != 0) {
            fprintf(stderr, "sepolicy: mount selinuxfs gagal: %s\n", strerror(errno));
            return -1;
        }
    }
    // libselinux statis menentukan titik mount saat start; set ulang secara eksplisit.
    set_selinuxmnt(SELINUXFS);
    return 0;
}

static int muat_ke_kernel(const char *path) {
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) {
        fprintf(stderr, "sepolicy: buka %s gagal: %s\n", path, strerror(errno));
        return -1;
    }
    struct stat st;
    if (fstat(fd, &st) != 0 || st.st_size <= 0) {
        close(fd);
        return -1;
    }
    char *data = malloc((size_t)st.st_size);
    if (!data) {
        close(fd);
        return -1;
    }
    size_t baca = 0;
    while (baca < (size_t)st.st_size) {
        ssize_t r = read(fd, data + baca, (size_t)st.st_size - baca);
        if (r < 0 && errno == EINTR) continue;
        if (r <= 0) {
            free(data);
            close(fd);
            return -1;
        }
        baca += (size_t)r;
    }
    close(fd);
    int hasil = security_load_policy(data, baca);
    if (hasil != 0) {
        fprintf(stderr, "sepolicy: security_load_policy gagal: %s\n", strerror(errno));
    }
    free(data);
    return hasil;
}

static int permissive_dari_cmdline(void) {
    FILE *f = fopen("/proc/cmdline", "re");
    if (!f) return 0;
    char buf[4096];
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    buf[n] = '\0';
    return strstr(buf, "androidboot.selinux=permissive") != NULL;
}

int sepolicy_muat(int paksa_permissive) {
    if (pasang_selinuxfs() != 0) return -1;

    char keluar[] = "/dev/sepolicy.XXXXXX";
    int fd = mkstemp(keluar);
    if (fd < 0) {
        fprintf(stderr, "sepolicy: mkstemp gagal: %s\n", strerror(errno));
        return -1;
    }
    close(fd);

    int r = kompilasi(keluar);
    if (r == 0) r = muat_ke_kernel(keluar);
    unlink(keluar);
    if (r != 0) return -1;

    int permissive = paksa_permissive || permissive_dari_cmdline();
    if (security_setenforce(permissive ? 0 : 1) != 0) {
        fprintf(stderr, "sepolicy: security_setenforce gagal: %s\n", strerror(errno));
        return -1;
    }
    fprintf(stderr, "sepolicy: kebijakan dimuat, mode %s\n",
            permissive ? "permissive" : "enforcing");
    // Yang belum ada di sini (ada di selinux.cpp Android): restorecon untuk
    // binary tahap berikutnya dan setexeccon("u:r:init:s0") sebelum exec.
    return 0;
}

#else

int main(int argc, char **argv) {
    const char *keluar = argc > 1 ? argv[1] : "/data/local/tmp/policy.uji";
    int r = kompilasi(keluar);
    fprintf(stderr, "uji: %s -> %s\n", keluar, r == 0 ? "OK" : "GAGAL");
    return r == 0 ? 0 : 1;
}

#endif
