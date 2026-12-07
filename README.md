# Kamiwarga-init-linux (branch `glibc`)

Porting **init first stage Android 16 (AOSP `android-16.0.0_r2`)** supaya dibangun terhadap
**glibc aarch64** (statis), lalu dilanjutkan ke `/sbin/init` milik rootfs Ubuntu di partisi `system_a`.
Target perangkat: Infinix X6880 (MediaTek MT6789, kernel 5.10 GKI). Android tidak dijalankan lagi.

Branch lain: `main` = repo minimal yang membangun init versi **bionic** memakai Soong di GitHub Actions
(sudah berhasil, dipakai sebagai rujukan).

---

## 1. Alur boot yang dituju

```
kernel 5.10 -> ramdisk
  |
  +-- init_first_stage (PID 1, glibc statis)          13 berkas AOSP + lapisan compat/
  |     mount /dev /proc /sys, muat modul kernel
  |     mount system_a (fs_mgr, libdm, AVB)
  |     exec tahap berikutnya
  |
  +-- tahap tengah  (compat/tahap_selinux.c)           pengganti SetupSelinux() AOSP
  |     sepolicy_muat():  /system/bin/secilc  -> kompilasi CIL (policy v33)
  |                       security_load_policy() -> setenforce (enforcing / permissive)
  |     restorecon node /dev
  |     RunRc("/etc/ubuntu-init.rc")                    compat/runrc.c
  |         mkdir, mount ext4 sdc67 -> /data, bind /var /home,
  |         overlay /usr /etc, exec cp seed
  |     restorecon biner tujuan, setexeccon (opsional)
  |
  +-- execv("/sbin/init")                              ada di system_a, bersebelahan /system/bin/init
```

Alasan SELinux dikompilasi tiap boot: hash `precompiled_sepolicy` di vendor (31.0) tidak cocok dengan
system yang lebih baru, jadi jalur "muat precompiled" tidak dipakai (sama seperti Android di perangkat ini).

---

## 2. Status ringkas

| Bagian | Status |
|---|---|
| Repo minimal `main`, build `init_first_stage` (bionic, Soong) di CI | SELESAI, terbukti |
| Branch `glibc` dibuat, sumber `glibc-pkgs` dan sumber AOSP masuk | SELESAI |
| Kompilasi CIL Android 16 dengan `/system/bin/secilc` di perangkat | SELESAI, hasil identik dengan uji awal |
| `libsepol` dan `libselinux` upstream statis aarch64 (PCRE2), shim, `sepolicy_muat` tersambung | SELESAI di CI (`glibc-selinux`) |
| Survei kompilasi 13 berkas first stage (clang lintas arsitektur) | SELESAI, 13 dari 13 bersih (hanya cek sintaks) |
| `runrc.c` mengurai `ubuntu-init.rc` | SELESAI untuk dry-run; belum dijalankan di perangkat |
| `tahap_selinux.c` | Sintaks lolos; belum disambungkan ke alur |
| `bp2ninja.py` + `glibc-libs.yml` (bangun pustaka dari `Android.bp`) | DITULIS, belum pernah dijalankan |
| Link `init_first_stage` statis | BELUM |
| Menyambung first stage -> tahap tengah -> `/sbin/init` | BELUM |
| Uji di perangkat (format `sdc67`, overlayfs, boot) | BELUM |
| Cara memasukkan ke ramdisk/boot image | BELUM dibahas |

---

## 3. Struktur repo (branch `glibc`)

```
.github/workflows/
    glibc-selinux.yml     uji bangun libsepol + libselinux (PCRE2) + shim + link statis
    glibc-survey.yml      survei kompilasi 13 berkas first stage
    glibc-libs.yml        bangun pustaka pendukung lewat bp2ninja (belum pernah jalan)
compat/                   lapisan pengganti fitur bionic/Android (lihat bagian 4)
rujukan/
    patch_reboot_utils.py buang backtrace unwindstack dari reboot_utils.cpp (di salinan CI)
    bp2ninja.py           Android.bp -> build.ninja untuk glibc aarch64
sepolicy_muat.c           kompilasi dan muat kebijakan SELinux
uji_link.c                memaksa linker menarik shim + muat + libselinux (uji link)
PEMICU_SURVEY             berkas pemicu: ubah isinya -> glibc-survey jalan
system/ external/ bootable/ packages/    sumber AOSP (init first stage + pustaka pendukung)
selinux/ glibc/ kmod/ lvm2/ cryptsetup/ util-linux/    sumber upstream (tanpa .git)
```

Catatan: folder `selinux/` (upstream) berbeda dari `external/selinux` (fork AOSP, **sengaja tidak disalin**).
Folder `glibc/`, `kmod/`, `lvm2/`, `cryptsetup/`, `util-linux/` belum dipakai build mana pun; CI sekarang memakai
libc statis dari paket `libc6-dev-arm64-cross`.

---

## 4. Fungsi tiap berkas di `compat/` dan akar

| Berkas | Fungsi |
|---|---|
| `compat/bionic_compat.h` | Di-include paksa (`-include`). Menyediakan header yang di bionic ikut ter-include otomatis tapi tidak di glibc (`grp.h`, `sys/ioctl.h`, `sys/xattr.h`, `<algorithm>`, dst.) dan `XATTR_NAME_SELINUX`. |
| `compat/android/api-level.h` | Pengganti `<android/api-level.h>`: konstanta `__ANDROID_API_*__`. |
| `compat/sys/system_properties.h` | Stub konstanta (`PROP_VALUE_MAX`). Properti di first stage ditangani cabang non-bionic milik `libbase`. |
| `compat/selinux/android.h` | Pengganti `<selinux/android.h>` AOSP (deklarasi dan flag `SELINUX_ANDROID_RESTORECON_*`). |
| `compat/selinux_android_shim.c` | `selinux_android_file_context_handle/set_sehandle/restorecon` di atas libselinux upstream: menggabung `file_contexts` lima partisi, `BASEONLY` + `DIGEST`, pemetaan flag. |
| `compat/selinux_vendor_versi.cpp` | `SelinuxGetVendorAndroidVersion()` seperti AOSP: baca `/vendor/etc/selinux/plat_sepolicy_vers.txt`, berhenti (abort) bila gagal. |
| `compat/runrc.c` | `runrc_jalankan()`: perintah `mkdir`, `mount`, `exec`. Membuat node `/dev/block/<nama>` dari sysfs bila belum ada. Dry-run: `RUNRC_KERING=1`. |
| `compat/tahap_selinux.c` | `tahap_selinux()`: muat kebijakan, restorecon `/dev`, `RunRc`, restorecon tujuan, `setexeccon`, `execv`. |
| `sepolicy_muat.c` | `sepolicy_muat(permissive)`: jalankan `/system/bin/secilc` dengan argumen seperti `selinux.cpp` AOSP, muat hasilnya, atur enforcing atau permissive. Mode uji: `-DSEPOLICY_UJI`. |
| `uji_link.c` | Program kosong yang memaksa link ke semua fungsi di atas (untuk uji link CI). |

---

## 5. Workflow GitHub Actions

| Workflow | Pemicu | Isi | Keluaran |
|---|---|---|---|
| `glibc-selinux.yml` | push ke `glibc` yang mengubah `compat/**`, `sepolicy_muat.c`, `uji_link.c`, atau workflow-nya | PCRE2 statis arm64 -> libsepol.a -> libselinux.a (`USE_PCRE2=y`, flag eksplisit) -> kompilasi shim/muat -> link statis | Summary: ukuran biner, `NEEDED=0` |
| `glibc-survey.yml` | ubah `PEMICU_SURVEY`, `compat/bionic_compat.h`, `compat/android/**`, atau workflow-nya | clang lintas arsitektur, `-fsyntax-only` 13 berkas first stage; tambalan reboot_utils, protoc, makro `-D` dari `init_defaults` | Summary: ringkasan per berkas, header hilang, error lain |
| `glibc-libs.yml` | ubah `rujukan/bp2ninja.py`, workflow-nya, atau `PEMICU_LIBS` | `bp2ninja.py` -> `build.ninja` -> bangun pustaka -> laporan kegagalan per pustaka -> coba link `init_first_stage` | Summary: tiga kotak (bp2ninja, laporan pustaka, percobaan link) |

Branch `main`: `Init_boot.yml` (workflow `init-boot`) membangun `init_first_stage` bionic dengan Soong dan menghasilkan
artifact `init-hasil` (biner) dan `daftar-repo` (`terpakai.txt`, `tidak_terpakai.txt`).

Cara membaca hasil: buka run -> **Summary** -> salin kotak laporan.

---

## 6. Skrip lokal (Termux, di `~`)

Folder penting: `~/init-aosp16` (repo lama lengkap), `~/init-minimal-export` (repo kerja = klon repo ini; branch `main` atau `glibc`),
`~/glibc-pkgs` (enam repo sumber upstream, masih berisi `.git`), `~/cil_android` (kebijakan SELinux hasil tarikan dari perangkat).
Di Termux `/tmp` tidak bisa ditulis: pakai `$HOME`.

### Menyusun repo minimal dan mendorongnya

| Skrip | Fungsi | Pakai |
|---|---|---|
| `sinkron_bp.py` | Menyalin dari repo lama berkas yang dirujuk `Android.bp` (srcs, glob) plus header di folder include dan berkas e2fsprogs | `python3 sinkron_bp.py ~/init-aosp16 ~/init-minimal-export [--terapkan]` (tanpa `--terapkan` = dry-run) |
| `salin_symlink.sh` | Menyalin symlink git (symlink-nya saja) dari repo lama | `bash salin_symlink.sh` lalu `bash salin_symlink.sh terapkan` |
| `banding_repo.sh` | Membandingkan repo lama dan baru: jumlah berkas, beda isi, symlink rusak | `bash banding_repo.sh` |
| `dorong_bertahap.sh` | Mendorong pohon besar per folder (maks 2.500 berkas per commit), batasi memori git, aman diulang | `bash dorong_bertahap.sh` (hanya di branch `glibc`) |
| `siapkan_aosp_glibc.sh` | Menyalin 13 berkas first stage + pustaka pendukung dari repo lama ke repo kerja (tanpa `external/selinux` dan `external/pcre`) | `bash siapkan_aosp_glibc.sh` (dry-run) lalu `... terapkan`; lewati proyek: `LEWATI="external/boringssl" bash ...` |

### Analisis (hanya membaca)

| Skrip | Fungsi | Pakai |
|---|---|---|
| `peta_porting.sh` | Pustaka dan fungsi khas bionic yang dipakai seluruh `system/core/init` | `bash peta_porting.sh` |
| `peta_first_stage.sh` | Sama, khusus modul `init_first_stage` (13 berkas, 28 `static_libs`) | `bash peta_first_stage.sh` |
| `lib_peta.sh` | Peta modul pustaka di `Android.bp`: `host_supported`, target, srcs, dependensi | `bash lib_peta.sh > ~/lib_peta.txt` |
| `cek_shim_selinux.sh` | Membandingkan `selinux_android_*` AOSP dengan libselinux upstream | `bash cek_shim_selinux.sh > ~/shim_selinux.txt` |

### SELinux di perangkat (butuh root)

| Skrip | Fungsi | Pakai |
|---|---|---|
| `cek_selinux.sh` | Mode enforcing, `policyvers`, config kernel, hash kebijakan partisi vs vendor | `bash cek_selinux.sh` |
| `ambil_cil.sh` | Menarik berkas CIL dan `file_contexts` dari perangkat ke `~/cil_android` | `bash ambil_cil.sh` |
| `uji_secilc.sh` | Kompilasi kebijakan dengan `/system/bin/secilc`, hasil `~/uji_secilc/policy.33` | `bash uji_secilc.sh` |

### Uji kode `compat/` tanpa CI

```bash
UP=$HOME/glibc-pkgs/selinux/libselinux/include
clang -fsyntax-only -Wall -I compat -I $UP compat/selinux_android_shim.c
clang -fsyntax-only -Wall -I compat -I $UP compat/tahap_selinux.c
clang -DRUNRC_UJI -O2 -o runrc_uji compat/runrc.c && RUNRC_KERING=1 ./runrc_uji ~/ubuntu-init.rc
clang -DSEPOLICY_UJI -O2 -o sepolicy_uji sepolicy_muat.c   # uji kompilasi kebijakan, tidak menyentuh kernel
```

---

## 7. Alur kerja sehari-hari

1. Ubah berkas di `~/init-minimal-export` (branch `glibc`).
2. `git add -A && git commit -m "..." && git push origin glibc`.
3. Workflow yang pathnya cocok berjalan sendiri. Untuk survei saja: `date > PEMICU_SURVEY`, commit, push.
4. Buka **Summary** run, salin laporannya, perbaiki, ulangi.

Untuk dorongan besar (ribuan berkas): jangan `git push` langsung, pakai `dorong_bertahap.sh`.

---

## 8. Catatan perangkat (X6880)

- Kernel 5.10 GKI: SELinux tidak bisa dimatikan (`SECURITY_SELINUX_DISABLE` dan `BOOTPARAM` tidak aktif).
  `SELINUX_DEVELOP=y` -> permissive lewat `security_setenforce(0)`.
- `policyvers` = 33, vendor `plat_sepolicy_vers` = 31.0.
- `/system/bin/secilc` berinterpreter `/system/bin/bootstrap/linker64`, jadi bisa dipanggil lewat `fork`+`exec` dari init glibc.
- `userdata` = `/dev/block/sdc67` (node `259:51`), sekarang f2fs terenkripsi. Untuk `/data` Ubuntu
  **harus diformat ulang** (OrangeFox: Wipe -> Advanced Wipe -> Data -> Change File System -> EXT4).
- Overlay di `ubuntu-init.rc` butuh `CONFIG_OVERLAY_FS` di kernel (belum dicek).

---

## 9. Jebakan yang sudah ditemui

- `git push` besar mati dengan `signal 9` -> pecah per folder (`dorong_bertahap.sh`).
- Menyalin repo yang masih berisi `.git` membuat Git hanya mencatat penunjuk kosong -> salin tanpa `.git`.
- `.gitignore` menahan berkas sumber penting (`*.m4`, `Makefile`, ...) -> `git add -f`.
- `git ls-files` hanya mendaftar symlink folder sebagai satu entri -> salin symlink-nya (`salin_symlink.sh`).
- Soong menolak glob `srcs` yang kosong dan `aidl_api/` yang hilang -> `sinkron_bp.py`.
- Folder include yang hilang tidak membuat Soong gagal, baru kompilasi yang gagal.
- `libselinux` upstream: `USE_PCRE2=n` memilih PCRE1 (tidak ada); pakai `USE_PCRE2=y` dan flag eksplisit.
- GCC menolak designated initializer yang urutannya salah; Clang menerima (AOSP memakai Clang).

---

## 10. Langkah berikutnya

1. Jalankan `glibc-libs` pertama kali dan perbaiki `bp2ninja.py` bertahap. TODO: di `main()` ada blok sisa
   (loop pertama dengan `ALIAS.get(...)` sebelum komentar `# (dibuat ulang di bawah ...)`) yang sebaiknya dihapus.
2. Lengkapi proyek yang dilaporkan hilang (misalnya `libz`, `libbrotli`, `libext4_utils`, `libchrome`, `liblogwrap`).
3. Sambungkan `libselinux` upstream ke rantai `libfs_mgr` dan link `init_first_stage` statis.
4. Sambungkan first stage -> `tahap_selinux()` -> `/sbin/init`, tentukan apakah tahap tengah biner terpisah.
5. Format `sdc67` ke ext4, cek `CONFIG_OVERLAY_FS`, uji `runrc.c` di perangkat.
6. Tentukan cara memasukkan biner ke ramdisk dan uji boot (mulai dari mode permissive).
