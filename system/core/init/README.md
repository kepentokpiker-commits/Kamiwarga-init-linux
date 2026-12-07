# Bahasa Android Init

Bahasa Android Init terdiri dari lima kelas pernyataan utama: **Action**, **Command**, **Service**, **Option**, dan **Import**.

Semua pernyataan ini berorientasi baris, terdiri dari token yang dipisahkan oleh spasi putih (*whitespace*). *Escape* *backslash* gaya C dapat digunakan untuk menyisipkan spasi putih ke dalam token. Tanda kutip ganda (`"..."`) juga dapat digunakan untuk mencegah spasi putih memecah teks menjadi beberapa token. Karakter *backslash* (`\`) saat berada di akhir baris dapat digunakan untuk pelipatan baris (*line-folding*).

Baris yang diawali `#` (spasi putih di awal diperbolehkan) adalah komentar.

Properti sistem dapat diekspansi menggunakan sintaks `${property.name}`. Ini juga berfungsi dalam konteks yang memerlukan penggabungan (*concatenation*), seperti `import /init.recovery.${ro.hardware}.rc`.

**Action** dan **Service** secara implisit mendeklarasikan bagian (*section*) baru. Semua **Command** atau **Option** milik bagian yang paling baru dideklarasikan. **Command** atau **Option** sebelum bagian pertama akan diabaikan.

**Service** memiliki nama yang unik. Jika **Service** kedua didefinisikan dengan nama yang sama seperti yang sudah ada, definisi kedua diabaikan dan pesan galat dicatat ke log.

## Berkas `.rc` Init

Bahasa init digunakan dalam berkas teks biasa berekstensi `.rc`. Biasanya terdapat beberapa berkas ini di berbagai lokasi pada sistem, seperti dijelaskan di bawah.

`/system/etc/init/hw/init.rc` adalah berkas `.rc` utama dan dimuat oleh *executable* `init` di awal eksekusinya. Berkas ini bertanggung jawab atas pengaturan awal sistem.

`init` memuat semua berkas di dalam direktori `/{system,system_ext,vendor,odm,product}/etc/init/` segera setelah memuat berkas utama `/system/etc/init/hw/init.rc`. Hal ini dijelaskan lebih rinci pada bagian [Impor](#impor).

Perangkat lama tanpa mekanisme *first stage mount* sebelumnya dapat mengimpor skrip init saat `mount_all`, namun cara tersebut sudah *deprecated* dan tidak diizinkan untuk perangkat yang diluncurkan setelah Android Q.

Tujuan dari direktori-direktori tersebut adalah:

1. `/system/etc/init/` untuk item sistem inti seperti `SurfaceFlinger`, `MediaService`, dan `logd`.
2. `/vendor/etc/init/` untuk item vendor SoC seperti *action* atau *daemon* yang dibutuhkan fungsionalitas inti SoC.
3. `/odm/etc/init/` untuk item produsen perangkat (*device manufacturer*) seperti *action* atau *daemon* yang dibutuhkan sensor gerak atau fungsionalitas periferal lain.

Semua *service* yang *binary*-nya berada di partisi `system`, `vendor`, atau `odm` harus menempatkan entri *service*-nya ke berkas init `.rc` yang sesuai, yang terletak di direktori `/etc/init/` pada partisi tempat *binary* tersebut berada. Terdapat makro sistem *build*, `LOCAL_INIT_RC`, yang menangani hal ini untuk pengembang. Setiap berkas init `.rc` juga sebaiknya memuat *action* yang terkait dengan *service*-nya.

Contohnya adalah berkas `logcatd.rc` (pada `userdebug`) dan `Android.mk` yang berada di `system/core/logcat`. Makro `LOCAL_INIT_RC` pada `Android.mk` menempatkan `logcatd.rc` ke `/system/etc/init/` saat proses *build*. `init` memuat `logcatd.rc` saat perintah `mount_all` dan memungkinkan *service* dijalankan serta *action* diantrekan saat waktunya tepat.

Pemecahan berkas init `.rc` berdasarkan *daemon*-nya lebih disukai dibanding berkas init `.rc` monolitik yang digunakan sebelumnya. Pendekatan ini memastikan bahwa satu-satunya entri *service* yang dibaca `init` dan satu-satunya *action* yang dijalankan `init` sesuai dengan *service* yang *binary*-nya memang ada di sistem berkas—hal yang tidak selalu terjadi pada berkas init `.rc` monolitik. Selain itu, cara ini membantu penyelesaian *merge conflict* saat banyak *service* ditambahkan ke sistem, karena masing-masing masuk ke berkas terpisah.

## Berkas RC Berversi di dalam APEX

Sejak hadirnya *mainline* pada Android Q, masing-masing modul *mainline* membawa berkas `init.rc` sendiri di dalam batasnya. `init` memproses berkas-berkas ini sesuai pola penamaan `/apex/*/etc/*rc`.

Karena modul APEX harus berjalan pada lebih dari satu rilis Android, modul tersebut mungkin memerlukan parameter berbeda sebagai bagian dari *service* yang didefinisikan. Hal ini dicapai, mulai Android T, dengan menyertakan informasi versi SDK pada nama berkas init. Akhiran diubah dari `.rc` menjadi `.#rc`, di mana `#` adalah SDK pertama tempat berkas RC tersebut diterima. Berkas init khusus SDK=31 dapat dinamai `init.31rc`. Dengan skema ini, satu APEX dapat memuat beberapa berkas init. Berikut contohnya.

Untuk modul APEX dengan berkas-berkas berikut di `/apex/sample-module/apex/etc/`:

1. `init.rc`
2. `init.32rc`
3. `init.35rc`

Aturan pemilihan memilih nilai `.#rc` tertinggi yang tidak melebihi SDK sistem yang sedang berjalan. `.rc` polos diartikan sebagai `sdk=0`.

Saat APEX ini terpasang pada perangkat dengan SDK `<= 31`, sistem akan memproses `init.rc`. Saat terpasang pada perangkat dengan SDK 32, 33, atau 34, sistem akan memakai `init.32rc`. Saat terpasang pada perangkat dengan SDK `>= 35`, sistem akan memilih `init.35rc`.

Skema penamaan versi ini hanya digunakan untuk berkas init di dalam modul APEX; tidak berlaku untuk berkas init yang disimpan di `/system/etc/init`, `/vendor/etc/init`, atau direktori lain.

Skema penamaan ini tersedia setelah Android S.

## Action

*Action* adalah urutan perintah (*command*) bernama. *Action* memiliki *trigger* yang digunakan untuk menentukan kapan *action* dieksekusi. Ketika terjadi *event* yang cocok dengan *trigger* suatu *action*, *action* tersebut ditambahkan ke ekor antrean eksekusi (kecuali jika sudah ada di antrean).

Setiap *action* dalam antrean dikeluarkan secara berurutan dan setiap *command* di dalam *action* tersebut dieksekusi secara berurutan. `init` menangani aktivitas lain (pembuatan/penghancuran *device*, pengaturan properti, *restart* proses) "di antara" eksekusi *command* pada aktivitas tersebut.

Bentuk *action* adalah:

```text
on <trigger> [&& <trigger>]*
   <command>
   <command>
   <command>
```

*Action* ditambahkan ke antrean dan dieksekusi berdasarkan urutan berkas yang memuatnya di-*parse* (lihat bagian Impor), lalu secara berurutan di dalam satu berkas.

Misalnya jika sebuah berkas berisi:

```text
on boot
   setprop a 1
   setprop b 2

on boot && property:true=true
   setprop c 1
   setprop d 2

on boot
   setprop e 1
   setprop f 2
```

Maka ketika *trigger* `boot` terjadi dan diasumsikan properti `true` bernilai `true`, urutan *command* yang dieksekusi adalah:

```text
setprop a 1
setprop b 2
setprop c 1
setprop d 2
setprop e 1
setprop f 2
```

Jika properti `true` tidak bernilai `true` saat `boot` di-*trigger*, maka urutan *command* yang dieksekusi adalah:

```text
setprop a 1
setprop b 2
setprop e 1
setprop f 2
```

Jika properti `true` menjadi `true` *SETELAH* `boot` di-*trigger*, tidak ada yang akan dieksekusi. Kondisi `boot && property:true=true` akan bernilai `false` karena *trigger* `boot` adalah *event* yang sudah berlalu.

Perhatikan bahwa ketika `ro.property_service.async_persist_writes` bernilai `true`, tidak ada urutan pasti antara `setprop` persisten dan non-persisten. Misalnya:

```text
on boot
    setprop a 1
    setprop persist.b 2
```

Saat `ro.property_service.async_persist_writes` bernilai `true`, *trigger* untuk kedua properti ini dapat dieksekusi dalam urutan apa pun.

## Service

*Service* adalah program yang dijalankan oleh `init` dan (secara opsional) di-*restart* saat keluar (*exit*). Bentuk *service* adalah:

```text
service <name> <pathname> [ <argument> ]*
   <option>
   <option>
   ...
```

## Option

*Option* adalah pengubah (*modifier*) untuk *service*. *Option* memengaruhi bagaimana dan kapan `init` menjalankan *service*.

`capabilities [ <capability>* ]`
> Mengatur *capabilities* saat melakukan *exec* pada *service* ini. *capability* harus berupa Linux capability tanpa awalan `CAP_`, seperti `NET_ADMIN` atau `SETPCAP`. Lihat `http://man7.org/linux/man-pages/man7/capabilities.7.html` untuk daftar Linux capabilities.
> Jika tidak ada *capabilities* yang diberikan, perilakunya bergantung pada *user* tempat *service* berjalan:
> * jika *root*, *service* akan berjalan dengan semua *capabilities* (catatan: apakah *service* benar-benar dapat menggunakannya dikontrol oleh SELinux);
> * jika bukan *root*, semua *capabilities* akan dibuang (*dropped*).

`class <name> [ <name>* ]`
> Menentukan nama kelas untuk *service*. Semua *service* dalam kelas bernama dapat dijalankan atau dihentikan bersama. *Service* berada di kelas `default` jika tidak ditentukan melalui *option* `class`. Nama kelas tambahan setelah yang pertama (wajib) digunakan untuk mengelompokkan *service*.
> Kelas `animation` harus mencakup semua *service* yang diperlukan untuk *boot animation* maupun *shutdown animation*. Karena *service* ini dapat dijalankan sangat awal saat *bootup* dan berjalan hingga tahap akhir *shutdown*, akses ke partisi `/data` tidak dijamin. *Service* ini boleh memeriksa berkas di bawah `/data` tetapi tidak boleh membiarkan berkas tetap terbuka dan harus tetap bekerja saat `/data` tidak tersedia.

`console [<console>]`
> *Service* ini membutuhkan konsol. Parameter kedua opsional memilih konsol tertentu alih-alih *default*. *Default* `/dev/console` dapat diubah dengan mengatur parameter kernel `androidboot.console`. Dalam semua kasus, awalan `/dev/` harus dihilangkan, sehingga `/dev/tty0` ditulis cukup sebagai `console tty0`.
> *Option* ini menghubungkan `stdin`, `stdout`, dan `stderr` ke konsol. *Option* ini saling eksklusif (*mutually exclusive*) dengan *option* `stdio_to_kmsg`, yang hanya menghubungkan `stdout` dan `stderr` ke `kmsg`.

`critical [window=<fatal crash window mins>] [target=<fatal reboot target>]`
> Ini adalah *service* kritis perangkat. Jika keluar lebih dari empat kali dalam *fatal crash window mins* menit atau sebelum *boot* selesai, perangkat akan melakukan *reboot* ke *fatal reboot target*.
> Nilai *default* *fatal crash window mins* adalah `4`, dan nilai *default* *fatal reboot target* adalah `bootloader`.
> Untuk pengujian, *fatal reboot* dapat dilewati dengan mengatur properti `init.svc_debug.no_fatal.<service-name>` menjadi `true` untuk *service* kritis yang dimaksud.

`disabled`
> *Service* ini tidak akan otomatis berjalan bersama kelasnya. *Service* ini harus dijalankan secara eksplisit berdasarkan nama atau nama *interface*.

`enter_namespace <type> <path>`
> Memasuki *namespace* bertipe *type* yang berada di *path*. Hanya *network namespace* yang didukung dengan *type* bernilai `net`. Perhatikan bahwa hanya satu *namespace* untuk tiap *type* yang dapat dimasuki.

`file <path> <type>`
> Membuka *path* berkas dan meneruskan *file descriptor* (*fd*) ke proses yang dijalankan. *type* harus `r`, `w`, atau `rw`. Untuk *executable* native, lihat `android_get_control_file()` pada `libcutils`.

`gentle_kill`
> *Service* ini akan dikirim `SIGTERM` alih-alih `SIGKILL` saat dihentikan. Setelah *timeout* 200 ms, akan dikirim `SIGKILL`.

`group <groupname> [ <groupname>* ]`
> Berganti ke *groupname* sebelum melakukan *exec* pada *service* ini. *Groupname* tambahan setelah yang pertama (wajib) digunakan untuk mengatur *supplemental groups* proses (melalui `setgroups()`).
> Saat ini *default*-nya adalah `root`. (??? mungkin sebaiknya *default*-nya `nobody`)

`interface <interface name> <instance name>`
> Mengaitkan *service* ini dengan daftar *service* AIDL atau HIDL yang disediakannya. Nama *interface* harus berupa nama yang memenuhi syarat penuh (*fully-qualified name*) dan bukan nama nilai. Misalnya, ini digunakan agar `servicemanager` atau `hwservicemanager` dapat menjalankan *service* secara *lazy*. Jika banyak *interface* dilayani, *tag* ini dipakai berulang kali. Contoh entri *interface* HIDL: `interface vendor.foo.bar@1.0::IBaz default`. Untuk *interface* AIDL, gunakan `interface aidl <instance name>`. Nama *instance* untuk *interface* AIDL adalah nama yang terdaftar pada `servicemanager`, dan dapat dilihat dengan `adb shell dumpsys -l`.

`ioprio <class> <priority>`
> Mengatur prioritas I/O dan kelas prioritas I/O untuk *service* ini melalui *syscall* `SYS_ioprio_set`. *class* harus salah satu dari `rt`, `be`, atau `idle`. *priority* harus berupa bilangan bulat pada rentang `0` - `7`.

`keycodes <keycode> [ <keycode>* ]`
> Mengatur *keycode* yang akan memicu *service* ini. Jika semua tombol yang sesuai dengan *keycode* ditekan bersamaan, *service* akan berjalan. Ini biasanya dipakai untuk menjalankan *service* `bugreport`.
>
> *Option* ini dapat menerima properti alih-alih daftar *keycode*. Dalam hal ini, hanya satu *option* yang diberikan: nama properti dalam format ekspansi properti biasa. Properti harus berisi daftar nilai *keycode* yang dipisahkan koma atau teks `none` untuk menandakan bahwa *service* ini tidak merespons *keycode*.
>
> Misalnya, `keycodes ${some.property.name:-none}` di mana `some.property.name` terekspansi menjadi `"123,124,125"`. Karena *keycode* ditangani sangat awal di `init`, hanya properti `PRODUCT_DEFAULT_PROPERTY_OVERRIDES` yang dapat digunakan.

`memcg.limit_in_bytes <value>` dan `memcg.limit_percent <value>`
> Mengatur `memory.limit_in_bytes` milik *child* ke nilai minimum antara `limit_in_bytes` (dalam *byte*) dan `limit_percent` yang diartikan sebagai persentase dari ukuran memori fisik perangkat (hanya jika `memcg` ter-*mount*). Nilai harus lebih besar atau sama dengan `0`.

`memcg.limit_property <value>`
> Mengatur `memory.limit_in_bytes` milik *child* ke nilai properti yang ditentukan (hanya jika `memcg` ter-*mount*). Properti ini akan menimpa (*override*) nilai yang ditentukan melalui `memcg.limit_in_bytes` dan `memcg.limit_percent`.

`memcg.soft_limit_in_bytes <value>`
> Mengatur `memory.soft_limit_in_bytes` milik *child* ke nilai yang ditentukan (hanya jika `memcg` ter-*mount*), yang harus lebih besar atau sama dengan `0`.

`memcg.swappiness <value>`
> Mengatur `memory.swappiness` milik *child* ke nilai yang ditentukan (hanya jika `memcg` ter-*mount*), yang harus lebih besar atau sama dengan `0`.

`namespace <pid|mnt>`
> Memasuki PID atau *mount namespace* baru saat melakukan *fork* pada *service*.

`oneshot`
> Tidak me-*restart* *service* saat keluar (*exit*).

`onrestart`
> Menjalankan *Command* (lihat di bawah) saat *service* di-*restart*.

`oom_score_adjust <value>`
> Mengatur `/proc/self/oom_score_adj` milik *child* ke nilai yang ditentukan, yang harus berada pada rentang `-1000` hingga `1000`.

`override`
> Menandakan bahwa definisi *service* ini dimaksudkan untuk menimpa definisi sebelumnya untuk *service* dengan nama yang sama. Ini biasanya ditujukan bagi *service* di `/odm` untuk menimpa yang didefinisikan di `/vendor`. Definisi *service* terakhir yang di-*parse* oleh `init` dengan kata kunci ini adalah definisi yang akan digunakan untuk *service* tersebut. Perhatikan urutan berkas `init.rc` di-*parse*, karena memiliki kekhasan demi kompatibilitas mundur. Bagian **Impor** memiliki rincian lebih lanjut mengenai urutan ini.

`priority <priority>`
> Prioritas penjadwalan proses *service*. Nilai ini harus berada pada rentang `-20` hingga `19`. Prioritas *default* adalah `0`. Prioritas diatur melalui `setpriority()`.

`reboot_on_failure <target>`
> Jika proses ini tidak dapat dijalankan atau keluar dengan *exit code* selain `CLD_EXITED` atau status selain `0`, *reboot* sistem dengan *target* yang ditentukan pada *target*. *target* memakai format yang sama seperti parameter pada `sys.powerctl`. Ini terutama ditujukan untuk dipakai bersama *builtin* `exec_start` pada pemeriksaan wajib saat *boot*.

`restart_period <seconds>`
> Jika *service* non-`oneshot` keluar, *service* akan di-*restart* pada waktu mulai sebelumnya ditambah periode ini. Nilai *default* adalah `5s`. Ini dapat dipakai untuk membuat *service* periodik bersama *command* `timeout_period` di bawah. Misalnya, dapat diatur ke `3600` untuk menandakan *service* harus berjalan tiap jam atau `86400` untuk tiap hari. Dapat diatur lebih pendek dari `5s`, misalnya `0`, tetapi jeda minimum `5s` tetap diberlakukan jika *restart* disebabkan *crash*. Artinya, `<seconds>` kurang dari `5` hanya dihormati bila *service* keluar secara sengaja dan sukses (yaitu memanggil `exit(0)`).

`rlimit <resource> <cur> <max>`
> Menerapkan *rlimit* yang diberikan ke *service*. *rlimit* diwariskan oleh *child process*, sehingga secara efektif menerapkan *rlimit* tersebut ke pohon proses (*process tree*) yang dijalankan oleh *service* ini. Di-*parse* mirip seperti *command* `setrlimit` di bawah.

`seclabel <seclabel>`
> Berganti ke *seclabel* sebelum melakukan *exec* pada *service* ini. Utamanya dipakai oleh *service* yang dijalankan dari *rootfs*, misalnya `ueventd`, `adbd`. *Service* pada partisi `system` justru dapat memakai transisi berbasis kebijakan (*policy-defined transitions*) berdasarkan *security context* berkasnya. Jika tidak ditentukan dan tidak ada transisi yang didefinisikan di kebijakan, *default*-nya adalah konteks `init`.

`setenv <name> <value>`
> Mengatur variabel lingkungan *name* menjadi *value* pada proses yang dijalankan.

`shared_kallsyms`
> Jika diatur, `init` akan berperilaku seolah *service* menentukan `file /proc/kallsyms r`, kecuali *service* akan menerima duplikat dari satu *fd* yang disimpan `init` saat *second_stage* awal. *fd* ini mempertahankan visibilitas alamat bahkan setelah *sysctl* `kptr_restrict` di seluruh sistem diatur ke kondisi stabilnya di Android. Kemampuan membaca dari *fd* ini tetap dibatasi izin SELinux, yang perlu diberikan terpisah dan dibatasi *neverallow*. Karena kendala performa penggunaan *fd* bersama ini, seluruh penggunaan perlu berkoordinasi melalui *lock* `flock(LOCK_EX)` sementara pada *fd* `/proc/kallsyms` yang dibuka terpisah (karena *locking* memerlukan *open file description* yang berbeda).

`shutdown <shutdown_behavior>`
> Mengatur perilaku *shutdown* pada proses *service*. Jika tidak ditentukan, *service* dimatikan saat proses *shutdown* menggunakan `SIGTERM` dan `SIGKILL`. *Service* dengan *shutdown_behavior* bernilai `critical` tidak dimatikan saat *shutdown* hingga *shutdown* mengalami *timeout*. Saat *shutdown* *timeout*, *service* bertanda `shutdown critical` pun akan dimatikan. Jika *service* bertanda `shutdown critical` belum berjalan saat *shutdown* dimulai, *service* akan dijalankan.

`sigstop`
> Mengirim `SIGSTOP` ke *service* sesaat sebelum `exec` dipanggil. Ini ditujukan untuk *debugging*. Lihat bagian *Debugging init* di bawah tentang cara penggunaannya.

`socket <name> <type> <perm> [ <user> [ <group> [ <seclabel> ] ] ]`
> Membuat *UNIX domain socket* bernama `/dev/socket/<name>` dan meneruskan *fd*-nya ke proses yang dijalankan. *Socket* dibuat secara sinkron saat *service* berjalan. *type* harus `dgram`, `stream`, atau `seqpacket`. *type* dapat diakhiri `+passcred` untuk mengaktifkan `SO_PASSCRED` pada *socket* atau `+listen` untuk menjadikannya *listening socket* secara sinkron. *User* dan *group* *default*-nya `0`. *seclabel* adalah konteks keamanan SELinux untuk *socket*, yang secara *default* mengikuti konteks keamanan *service* (dari `seclabel` atau dihitung dari konteks keamanan *executable* *service*). Untuk *executable* native, lihat `android_get_control_socket()` pada `libcutils`.

`stdio_to_kmsg`
> Mengarahkan `stdout` dan `stderr` ke `/dev/kmsg_debug`. Ini berguna untuk *service* yang tidak memakai *logging* Android native saat *boot* awal dan pesan log-nya ingin ditangkap. Hanya aktif saat `/dev/kmsg_debug` aktif, yang hanya ada pada *build* `userdebug` dan `eng`. Saling eksklusif dengan *option* `console`, yang juga menghubungkan `stdin` ke konsol tertentu.

`task_profiles <profile> [ <profile>* ]`
> Mengatur *task profiles*. Sebelum Android U, profil diterapkan pada *thread* utama *service*. Mulai Android U ke atas, profil diterapkan ke seluruh proses *service*. Ini dirancang untuk menggantikan penggunaan *option* `writepid` dalam memindahkan proses ke *cgroup*.

`timeout_period <seconds>`
> Memberikan *timeout* yang setelahnya *service* akan dimatikan. Kata kunci `oneshot` dihormati di sini, sehingga *service* `oneshot` tidak otomatis di-*restart*, sedangkan *service* lain akan di-*restart*. Ini sangat berguna untuk membuat *service* periodik yang digabung dengan *option* `restart_period` di atas.

`updatable`
> Menandai bahwa *service* dapat ditimpa (melalui *option* `override`) lebih lanjut dalam urutan *boot* oleh APEX. Jika *service* dengan *option* `updatable` dijalankan sebelum semua APEX aktif, eksekusinya ditunda hingga aktivasi selesai. *Service* yang tidak ditandai `updatable` tidak dapat ditimpa oleh APEX.

`user <username>`
> Berganti ke *username* sebelum melakukan *exec* pada *service* ini. Saat ini *default*-nya adalah `root`. (??? mungkin sebaiknya *default*-nya `nobody`)
> Mulai Android M, proses harus menggunakan *option* ini meskipun memerlukan Linux capabilities. Sebelumnya, untuk memperoleh Linux capabilities, proses harus berjalan sebagai `root`, meminta *capabilities*, lalu turun ke *uid* yang diinginkan. Terdapat mekanisme baru melalui `fs_config` yang memungkinkan produsen perangkat menambahkan Linux capabilities ke *binary* tertentu pada sistem berkas; lihat `http://source.android.com/devices/tech/config/filesystem.html`. Dengan mekanisme baru ini, proses dapat memakai *option* `user` untuk memilih *uid* yang diinginkan tanpa pernah berjalan sebagai `root`.
> Mulai Android O, proses juga dapat meminta *capabilities* langsung di berkas `.rc`-nya. Lihat *option* `capabilities` di atas.

`writepid <file> [ <file>* ]`
> Menulis PID *child* ke berkas-berkas yang diberikan saat melakukan *fork*. Ditujukan untuk penggunaan *cgroup*/*cpuset*. Jika tidak ada berkas di bawah `/dev/cpuset/` yang ditentukan, tetapi properti sistem `ro.cpuset.default` diatur ke nama *cpuset* non-kosong (misalnya `/foreground`), maka PID ditulis ke berkas `/dev/cpuset/<cpuset_name>/tasks`. Penggunaan *option* ini untuk memindahkan proses ke *cgroup* sudah usang (*obsolete*); gunakan *option* `task_profiles` sebagai gantinya.

## Trigger

*Trigger* pada suatu *action* menentukan satu atau lebih kondisi yang bila terpenuhi akan mengeksekusi *command* di dalam *action* tersebut. Satu *trigger* menyandikan satu kondisi atomik, dan beberapa *trigger* dapat digabungkan menggunakan operator `&&` untuk membentuk kondisi AND yang lebih besar.

Terdapat dua jenis *trigger*: *event trigger* dan *action trigger* (properti). Satu *action* dapat memiliki banyak *property trigger* tetapi hanya boleh memiliki satu *event trigger*.

*Event trigger* berbentuk `<event>` di mana `<event>` adalah nama tahap *boot* seperti `early-init` atau `boot`. *Trigger* ini terpenuhi ketika `init` mencapai tahap tersebut melalui *command* `trigger` atau fungsi `QueueEventTrigger()` di *executable* `init`.

*Property trigger* berbentuk `property:<name>=<value>`. *Trigger* ini terpenuhi ketika properti bernama `<name>` ditemukan memiliki nilai `<value>` saat pemeriksaan dilakukan. Bagian `<value>` dapat berupa `*` untuk mencocokkan nilai apa pun.

Pemeriksaan *property trigger* dilakukan pada kasus-kasus berikut:

* Semua *property trigger* diperiksa setidaknya sekali ketika *event* `boot` selesai (yaitu ketika *command* terakhir di bawah `on boot ...` selesai).
* Setelah pemeriksaan satu kali (*one-time check*) tersebut, `property:a=b` diperiksa ketika properti `a` baru dibuat, atau ketika properti tersebut diberi nilai baru.
* *Property trigger* juga diperiksa ketika *trigger* lain pada *action* yang sama diperiksa. Misalnya, `property:a=b && property:c=d` diperiksa tidak hanya saat properti `a` mendapat nilai baru, tetapi juga saat properti `c` mendapat nilai baru (dan tentu saja saat *one-time check*).
* Sebelum *one-time check*, `property:a=b` tanpa *event trigger* **TIDAK** diperiksa, meskipun properti `a` mendapat nilai baru. Perlu diperhatikan karena ini perilaku yang kurang intuitif dan sayangnya tidak dapat diubah demi kompatibilitas.

Beberapa contoh:

`on property:a=b` dieksekusi dalam dua kasus:

1. saat *one-time check* jika properti `a` bernilai `b` pada saat itu.
2. jika properti `a` diatur atau diubah menjadi `b` setelah *one-time check*, tetapi tidak sebelumnya.

`on property:a=b && property:c=d` dieksekusi dalam tiga kasus:

1. saat *one-time check* jika properti `a` bernilai `b` dan properti `c` bernilai `d` pada saat itu.
2. (setelah *one-time check*) properti `a` menjadi `b` sementara properti `c` sudah sama dengan `d`.
3. (setelah *one-time check*) properti `c` menjadi `d` sementara properti `a` sudah sama dengan `b`.

`on property:a=b && post-fs` dieksekusi dalam satu kasus saja:

1. `post-fs` di-*trigger* sementara properti `a` sudah sama dengan `b`. Ini **TIDAK** dieksekusi ketika properti `a` menjadi `b` SETELAH `post-fs`.

## Urutan Trigger

`init` menggunakan urutan *trigger* berikut saat *boot* awal. Ini adalah *trigger* bawaan (*built-in*) yang didefinisikan di `init.cpp`.

1. `early-init` — Yang pertama dalam urutan, di-*trigger* setelah *cgroup* dikonfigurasi tetapi sebelum *coldboot* `ueventd` selesai.
2. `init` — Di-*trigger* setelah *coldboot* selesai.
3. `charger` — Di-*trigger* jika `ro.bootmode == "charger"`.
4. `late-init` — Di-*trigger* jika `ro.bootmode != "charger"`, atau melalui `healthd` yang men-*trigger* *boot* dari mode pengisian daya (*charging mode*).

*Trigger* sisanya dikonfigurasi di `init.rc` dan bukan *built-in*. Urutan *default* untuk *trigger* ini ditentukan di bawah *event* `on late-init` pada `init.rc`. *Action* internal pada `init.rc` dihilangkan dari daftar berikut:

1. `early-fs` — Menjalankan `vold`.
2. `fs` — `vold` sudah aktif. Me-*mount* partisi yang tidak ditandai *first-stage* atau *latemounted*.
3. `post-fs` — Mengonfigurasi apa pun yang bergantung pada *mount* awal.
4. `late-fs` — Me-*mount* partisi yang ditandai *latemounted*.
5. `post-fs-data` — Me-*mount* dan mengonfigurasi `/data`; menyiapkan enkripsi. `/metadata` diformat ulang di sini jika gagal di-*mount* pada *first-stage init*.
6. `post-fs-data-checkpointed` — Di-*trigger* ketika `vold` selesai melakukan *commit* *checkpoint* setelah pembaruan OTA. Tidak di-*trigger* jika *checkpointing* tidak diperlukan atau tidak didukung.
7. `bpf-progs-loaded` — Menjalankan hal-hal yang ingin jalan secepatnya tetapi membutuhkan eBPF (termasuk `netd`).
8. `zygote-start` — Menjalankan `zygote`.
9. `early-boot` — Setelah `zygote` berjalan.
10. `boot` — Setelah *action* `early-boot` selesai.

## Command

`bootchart [start|stop]`
> Memulai/menghentikan *bootcharting*. Ini terdapat pada berkas `init.rc` *default*, tetapi *bootcharting* hanya aktif jika berkas `/data/bootchart/enabled` ada; jika tidak, `bootchart start/stop` tidak melakukan apa-apa (*no-op*).

`chmod <octal-mode> <path>`
> Mengubah izin akses berkas.

`chown <owner> <group> <path>`
> Mengubah pemilik dan grup berkas.

`class_start <serviceclass>`
> Menjalankan semua *service* pada kelas yang ditentukan jika belum berjalan. Lihat entri `start` untuk informasi lebih lanjut tentang menjalankan *service*.

`class_stop <serviceclass>`
> Menghentikan dan menonaktifkan (*disable*) semua *service* pada kelas yang ditentukan jika sedang berjalan.

`class_reset <serviceclass>`
> Menghentikan semua *service* pada kelas yang ditentukan jika sedang berjalan, tanpa menonaktifkannya. *Service* dapat dijalankan kembali nanti memakai `class_start`.

`class_restart [--only-enabled] <serviceclass>`
> Me-*restart* semua *service* pada kelas yang ditentukan. Jika `--only-enabled` ditentukan, *service* yang di-*disable* dilewati.

`copy <src> <dst>`
> Menyalin berkas. Mirip `write`, tetapi berguna untuk data biner/berukuran besar.
> Terkait berkas `src`, menyalin dari berkas *symbolic link* dan berkas yang *world-writable* atau *group-writable* tidak diperbolehkan.
> Terkait berkas `dst`, mode *default* yang dibuat adalah `0600` jika belum ada, dan akan dipotong (*truncated*) jika `dst` adalah berkas reguler biasa dan sudah ada.

`copy_per_line <src> <dst>`
> Menyalin berkas baris demi baris. Mirip `copy`, tetapi berguna saat `dst` adalah *node* `sysfs` yang tidak menangani banyak baris data sekaligus.

`domainname <name>`
> Mengatur nama domain.

`enable <servicename>`
> Mengubah *service* yang di-*disable* menjadi aktif seolah *service* tidak menentukan `disabled`. Jika *service* seharusnya berjalan, *service* akan dijalankan saat itu juga. Biasanya dipakai saat *bootloader* mengatur variabel yang menandakan *service* tertentu perlu dijalankan saat dibutuhkan. Misalnya:

```text
on property:ro.boot.myfancyhardware=1
    enable my_fancy_service_for_my_fancy_hardware
```

`exec [ <seclabel> [ <user> [ <group>* ] ] ] -- <command> [ <argument>* ]`
> Melakukan *fork* dan menjalankan *command* dengan argumen yang diberikan. *Command* dimulai setelah `--` sehingga konteks keamanan, *user*, dan *supplementary groups* opsional dapat diberikan. Tidak ada *command* lain yang dijalankan hingga proses ini selesai. *seclabel* dapat berupa `-` untuk menandakan *default*. Properti diekspansikan di dalam *argument*. `init` menghentikan eksekusi *command* hingga proses hasil *fork* keluar.

`exec_background [ <seclabel> [ <user> [ <group>* ] ] ] -- <command> [ <argument>* ]`
> Melakukan *fork* dan menjalankan *command* dengan argumen yang diberikan. Ini ditangani mirip *command* `exec`. Perbedaannya adalah `init` tidak menghentikan eksekusi *command* lain hingga proses selesai untuk `exec_background`.

`exec_start <service>`
> Menjalankan *service* tertentu dan menghentikan pemrosesan *command* `init` berikutnya hingga *service* tersebut selesai/kembali. *Command* ini berfungsi mirip *command* `exec`, tetapi memakai definisi *service* yang sudah ada alih-alih vektor argumen `exec`.

`export <name> <value>`
> Mengatur variabel lingkungan *name* sama dengan *value* pada lingkungan global (yang akan diwarisi oleh semua proses yang dijalankan setelah *command* ini dieksekusi).

`hostname <name>`
> Mengatur *host name*.

`ifup <interface>`
> Mengaktifkan *network interface* *interface* menjadi *online*.

`insmod [-f] <path> [<options>]`
> Memasang modul di *path* dengan opsi yang ditentukan. `-f`: memaksa pemasangan modul meskipun versi *kernel* yang berjalan dan versi *kernel* saat modul dikompilasi tidak cocok.

`interface_start <name>` \
`interface_restart <name>` \
`interface_stop <name>`
> Mencari *service* yang menyediakan *interface* *name* jika ada dan menjalankan *command* `start`, `restart`, atau `stop` pada *service* tersebut secara berurutan. *name* dapat berupa nama HIDL penuh dengan format `<interface>/<instance>`, atau nama AIDL dengan format `aidl/<interface>`, misalnya `android.hardware.secure_element@1.1::ISecureElement/eSE1` atau `aidl/aidl_lazy_test_1`.
>
> Perhatikan bahwa *command* ini hanya bekerja pada *interface* yang ditentukan oleh *option* *service* `interface`, bukan *interface* yang didaftarkan saat *runtime*.
>
> Contoh penggunaan *command* ini: \
> `interface_start android.hardware.secure_element@1.1::ISecureElement/eSE1` akan menjalankan *service* HIDL yang menyediakan *interface* `android.hardware.secure_element@1.1` dan *instance* `eSE1`. \
> `interface_start aidl/aidl_lazy_test_1` akan menjalankan *service* AIDL yang menyediakan *interface* `aidl_lazy_test_1`.

`load_exports <path>`
> Membuka berkas di *path* dan mengekspor variabel lingkungan global yang dideklarasikan di sana. Setiap baris harus berformat `export <name> <value>`, seperti dijelaskan di atas.

`load_system_props`
> (*Action* ini *deprecated* dan *no-op*.)

`load_persist_props`
> Memuat properti persisten ketika `/data` telah didekripsi. Ini disertakan pada `init.rc` *default*.

`loglevel <level>`
> Mengatur level log `init` ke nilai integer dari `7` (semua *logging*) hingga `0` (*fatal logging* saja). Nilai numerik sesuai dengan level log *kernel*, tetapi *command* ini tidak memengaruhi level log *kernel*. Gunakan *command* `write` untuk menulis ke `/proc/sys/kernel/printk` guna mengubahnya. Properti diekspansikan di dalam *level*.

`mark_post_data`
> (*Action* ini *deprecated* dan *no-op*.)

`mkdir <path> [<mode>] [<owner>] [<group>] [encryption=<action>] [key=<key>]`
> Membuat direktori di *path*, secara opsional dengan *mode*, *owner*, dan *group* yang diberikan. Jika tidak diberikan, direktori dibuat dengan izin `755` serta dimiliki *user* `root` dan *group* `root`. Jika diberikan, *mode*, *owner*, dan *group* akan diperbarui bila direktori sudah ada.
> Jika direktori belum ada, direktori akan menerima *security context* dari kebijakan SELinux saat ini atau induknya jika tidak ditentukan di kebijakan. Jika direktori sudah ada, *security context*-nya tidak diubah (meskipun berbeda dari kebijakan).
>
> *action* dapat berupa salah satu dari:
> * `None`: tidak mengambil tindakan enkripsi; direktori akan terenkripsi jika induknya terenkripsi.
> * `Require`: mengenkripsi direktori, membatalkan (*abort*) proses *boot* jika enkripsi gagal.
> * `Attempt`: mencoba mengatur kebijakan enkripsi, tetapi tetap lanjut jika gagal.
> * `DeleteIfNecessary`: menghapus direktori secara rekursif jika perlu untuk mengatur kebijakan enkripsi.
>
> *key* dapat berupa salah satu dari:
> * `ref`: memakai kunci DE di seluruh sistem (*systemwide DE key*).
> * `per_boot_ref`: memakai kunci yang baru dibuat pada setiap *boot*.

`mount_all [ <fstab> ] [--<option>]`
> Memanggil `fs_mgr_mount_all` pada *fstab* berformat `fs_mgr` yang diberikan dengan opsi opsional `--early` dan `--late`.
> Dengan `--early`, *executable* `init` akan melewati entri ber-flag `latemount` dan men-*trigger* *event* status enkripsi *fs*. Dengan `--late`, *executable* `init` hanya akan me-*mount* entri ber-flag `latemount`. Secara *default*, tidak ada opsi yang diatur, dan `mount_all` akan memproses semua entri pada *fstab* yang diberikan.
> Jika parameter *fstab* tidak ditentukan, berkas `fstab.${ro.boot.fstab_suffix}`, `fstab.${ro.hardware}`, atau `fstab.${ro.hardware.platform}` akan dicari di bawah `/odm/etc`, `/vendor/etc`, atau `/` saat *runtime*, sesuai urutan tersebut.

`mount <type> <device> <dir> [ <flag>* ] [<options>]`
> Mencoba me-*mount* *device* bernama ke direktori *dir*.
> *flag* mencakup `ro`, `rw`, `remount`, `noatime`, ...
> *options* mencakup `barrier=1`, `noauto_da_alloc`, `discard`, ... sebagai *string* terpisah koma, misalnya `barrier=1,noauto_da_alloc`.

`perform_apex_config [--bootstrap]`
> Menjalankan tugas setelah APEX di-*mount*. Misalnya, membuat direktori data untuk APEX yang ter-*mount*, me-*parse* berkas konfigurasi darinya, dan memperbarui konfigurasi *linker*. Ditujukan untuk dipakai sekali ketika `apexd` memberi tahu *event* *mount* dengan mengatur `apexd.status` menjadi `ready`.
> Gunakan `--bootstrap` saat memanggil di *bootstrap mount namespace*.

`restart [--only-if-running] <service>`
> Menghentikan dan me-*restart* *service* yang sedang berjalan, tidak melakukan apa-apa jika *service* sedang di-*restart*, atau langsung menjalankan *service* jika belum berjalan. Jika `--only-if-running` ditentukan, *service* hanya di-*restart* jika sedang berjalan.

`restorecon <path> [ <path>* ]`
> Mengembalikan berkas bernama *path* ke *security context* yang ditentukan di konfigurasi `file_contexts`. Tidak diperlukan untuk direktori yang dibuat oleh `init.rc` karena direktori tersebut otomatis diberi label yang tepat oleh `init`.

`restorecon_recursive <path> [ <path>* ]`
> Secara rekursif mengembalikan pohon direktori bernama *path* ke *security context* yang ditentukan di konfigurasi `file_contexts`.

`rm <path>`
> Memanggil `unlink(2)` pada *path* yang diberikan. Anda mungkin ingin memakai `exec -- rm ...` sebagai gantinya (asalkan partisi `system` sudah ter-*mount*).

`rmdir <path>`
> Memanggil `rmdir(2)` pada *path* yang diberikan.

`readahead <file|dir> [--fully]`
> Memanggil `readahead(2)` pada berkas atau berkas-berkas di dalam direktori yang diberikan. Gunakan opsi `--fully` untuk membaca seluruh isi berkas.

`setprop <name> <value>`
> Mengatur properti sistem *name* menjadi *value*. Properti diekspansikan di dalam *value*.

`setrlimit <resource> <cur> <max>`
> Mengatur *rlimit* untuk suatu *resource*. Ini berlaku untuk semua proses yang dijalankan setelah *limit* diatur. Ditujukan untuk diatur awal di `init` dan diterapkan secara global.
> *resource* paling baik ditentukan memakai representasi teksnya (`cpu`, `rtio`, dll. atau `RLIM_CPU`, `RLIM_RTIO`, dll.). Dapat juga ditentukan sebagai nilai `int` yang sesuai dengan *enum* *resource*.
> *cur* dan *max* dapat berupa `unlimited` atau `-1` untuk menandakan *rlimit* tak terbatas.

`start <service>`
> Menjalankan *service* jika belum berjalan.
> Perhatikan bahwa ini *tidak* sinkron, dan meskipun sinkron pun, tidak ada jaminan *scheduler* sistem operasi akan mengeksekusi *service* cukup lama untuk menjamin status *service* tersebut. Lihat *command* `exec_start` untuk versi sinkron dari `start`.
>
> Hal ini menimbulkan konsekuensi penting bahwa jika *service* menyediakan fungsionalitas bagi *service* lain, seperti menyediakan kanal komunikasi, sekadar menjalankan *service* ini sebelum *service* lainnya *tidak* cukup untuk menjamin kanal tersebut sudah terbentuk sebelum *service* lain memintanya. Harus ada mekanisme terpisah untuk memberikan jaminan tersebut.

`stop <service>`
> Menghentikan *service* agar tidak berjalan jika sedang berjalan.

`swapon_all [ <fstab> ]`
> Memanggil `fs_mgr_swapon_all` pada berkas *fstab* yang diberikan. Jika parameter *fstab* tidak ditentukan, `fstab.${ro.boot.fstab_suffix}`, `fstab.${ro.hardware}`, atau `fstab.${ro.hardware.platform}` akan dicari di bawah `/odm/etc`, `/vendor/etc`, atau `/` saat *runtime*, sesuai urutan tersebut.
>
> `swapon_all` sudah *deprecated* dan tidak melakukan apa-apa jika *AConfig flag* `mmd_enabled` pada *namespace* `system_performance` serta *sysprop* `mmd.zram.enabled` aktif. OEM yang memutuskan memakai `mmd` untuk mengelola `zram` harus menghapus entri `zram` dari `fstab` atau menghapus pemanggilan `swapon_all` dari skrip `init` mereka.
>
> `swapon_all` tetap mendukung pengaturan perangkat *swap* non-`zram`.
>
> `swapon_all` pada mode *recovery* tetap mendukung pengaturan `zram` karena `mmd` tidak mendukung mode *recovery*.

`swapoff <path>`
> Menghentikan *swapping* ke berkas atau *block device* yang ditentukan oleh *path*.

`symlink <target> <path>`
> Membuat *symbolic link* di *path* dengan nilai *target*.

`sysclktz <minutes_west_of_gmt>`
> Mengatur dasar jam sistem (`0` jika jam sistem berdetak dalam GMT).

`trigger <event>`
> Men-*trigger* *event*. Digunakan untuk mengantrekan *action* dari *action* lain.

`umount <path>`
> Me-*unmount* *filesystem* yang ter-*mount* di *path* tersebut.

`umount_all [ <fstab> ]`
> Memanggil `fs_mgr_umount_all` pada berkas *fstab* yang diberikan. Jika parameter *fstab* tidak ditentukan, `fstab.${ro.boot.fstab_suffix}`, `fstab.${ro.hardware}`, atau `fstab.${ro.hardware.platform}` akan dicari di bawah `/odm/etc`, `/vendor/etc`, atau `/` saat *runtime*, sesuai urutan tersebut.

`verity_update_state`
> Detail implementasi internal yang dipakai untuk memperbarui status `dm-verity` dan mengatur properti `partition.<_mount-point_>.verified` yang dipakai oleh `adb remount` karena `fs_mgr` tidak dapat mengaturnya langsung sendiri. Ini diperlukan sejak Android 12, karena `CtsNativeVerifiedBootTestCases` akan membaca properti `partition.${partition}.verified.hash_alg` untuk memeriksa bahwa `sha1` tidak dipakai. Lihat `https://r.android.com/1546980` untuk rincian lebih lanjut.

`wait <path> [ <timeout> ]`
> Melakukan *polling* keberadaan berkas yang diberikan dan kembali saat ditemukan atau *timeout* tercapai. Jika *timeout* tidak ditentukan, *default*-nya saat ini adalah lima detik. Nilai *timeout* dapat berupa detik pecahan dalam notasi titik mengambang (*floating point*).

`wait_for_prop <name> <value>`
> Menunggu properti sistem *name* bernilai *value*. Properti diekspansikan di dalam *value*. Jika properti *name* sudah bernilai *value*, langsung lanjutkan.

`write <path> <content>`
> Membuka berkas di *path* dan menulis *string* ke dalamnya dengan `write(2)`. Jika berkas belum ada, berkas akan dibuat. Jika sudah ada, isinya akan dipotong (*truncated*). Properti diekspansikan di dalam *content*.

## Impor

`import <path>`
> Me-*parse* berkas konfigurasi `init`, memperluas konfigurasi saat ini. Jika *path* adalah direktori, setiap berkas di dalam direktori tersebut di-*parse* sebagai berkas konfigurasi. Ini tidak rekursif; subdirektori di dalamnya tidak akan di-*parse*.

Kata kunci `import` bukan *command*, melainkan bagiannya sendiri, artinya tidak terjadi sebagai bagian dari *Action*, melainkan impor ditangani saat sebuah berkas sedang di-*parse* dan mengikuti logika di bawah.

*Executable* `init` mengimpor berkas `.rc` hanya pada tiga waktu:

1. Saat mengimpor `/system/etc/init/hw/init.rc` atau skrip yang ditunjukkan oleh properti `ro.boot.init_rc` saat *boot* awal.
2. Saat mengimpor `/{system,system_ext,vendor,odm,product}/etc/init/` segera setelah mengimpor `/system/etc/init/hw/init.rc`.
3. (*Deprecated*) Saat mengimpor `/{system,vendor,odm}/etc/init/` atau berkas `.rc` pada *path* tertentu saat `mount_all`, tidak diizinkan untuk perangkat yang diluncurkan setelah Android Q.

Urutan berkas diimpor agak kompleks karena alasan kompatibilitas lama. Urutan berikut dijamin:

1. `/system/etc/init/hw/init.rc` di-*parse*, lalu secara rekursif setiap impornya di-*parse*.
2. Isi `/system/etc/init/` diurutkan secara alfabetis dan di-*parse* berurutan, dengan impor terjadi secara rekursif setelah tiap berkas di-*parse*.
3. Langkah 2 diulang untuk `/system_ext/etc/init`, `/vendor/etc/init`, `/odm/etc/init`, dan `/product/etc/init`.

*Pseudocode* di bawah dapat menjelaskan ini lebih jelas:

```text
fn Import(file)
  Parse(file)
  for (import : file.imports)
    Import(import)

Import(/system/etc/init/hw/init.rc)
Directories = [/system/etc/init, /system_ext/etc/init, /vendor/etc/init, /odm/etc/init, /product/etc/init]
for (directory : Directories)
  files = <Alphabetical contents directory's of order>
  for (file : files)
    Import(file)
```

*Action* dieksekusi sesuai urutan saat di-*parse*. Misalnya *action* `post-fs-data` di `/system/etc/init/hw/init.rc` selalu menjadi *action* `post-fs-data` pertama yang dieksekusi sesuai urutan kemunculannya di berkas tersebut. Kemudian *action* `post-fs-data` dari impor `/system/etc/init/hw/init.rc` sesuai urutan impornya, dan seterusnya.

## Properti

`init` menyediakan informasi status melalui properti berikut.

`init.svc.<name>`
> Status *service* bernama (`"stopped"`, `"stopping"`, `"running"`, `"restarting"`).

`dev.mnt.dev.<mount_point>`, `dev.mnt.blk.<mount_point>`, `dev.mnt.rootdisk.<mount_point>`
> Nama dasar *block device* yang terkait dengan *mount_point*. Karakter `/` pada *mount_point* diganti `.`, dan jika merujuk ke *root mount point* `/`, akan memakai `/root`.
> * `dev.mnt.dev.<mount_point>` menunjukkan *block device* yang terpasang ke *filesystem* (misalnya `dm-N` atau `sdaN`/`mmcblk0pN` untuk mengakses `/sys/fs/ext4/${dev.mnt.dev.<mount_point>}/`).
> * `dev.mnt.blk.<mount_point>` menunjukkan partisi *disk* dari *block device* di atas (misalnya `sdaN` / `mmcblk0pN` untuk mengakses `/sys/class/block/${dev.mnt.blk.<mount_point>}/`).
> * `dev.mnt.rootdisk.<mount_point>` menunjukkan *root disk* yang memuat partisi *disk* di atas (misalnya `sda` / `mmcblk0` untuk mengakses `/sys/class/block/${dev.mnt.rootdisk.<mount_point>}/queue`).

`init` merespons properti yang diawali `ctl.`. Properti ini berformat `ctl.[<target>_]<command>` dan *value* properti sistem dipakai sebagai parameter. *target* bersifat opsional dan menentukan *option* *service* yang dimaksud untuk dicocokkan dengan *value*. Hanya ada satu *option* untuk *target*, yaitu `interface`, yang menandakan *value* mengacu pada *interface* yang disediakan *service*, bukan nama *service* itu sendiri.

Misalnya:

`SetProperty("ctl.start", "logd")` akan menjalankan *command* `start` pada `logd`.

`SetProperty("ctl.interface_start", "aidl/aidl_lazy_test_1")` akan menjalankan *command* `start` pada *service* yang mengekspos *interface* `aidl aidl_lazy_test_1`.

Perhatikan bahwa properti ini hanya bisa diatur (*settable*); nilainya kosong saat dibaca.

Daftar *command*-nya adalah sebagai berikut.

`start` \
`restart` \
`stop` \
Setara dengan memakai *command* `start`, `restart`, dan `stop` pada *service* yang ditentukan oleh *value* properti.

`oneshot_on` dan `oneshot_off` akan mengaktifkan atau menonaktifkan *flag* `oneshot` untuk *service* yang ditentukan oleh *value* properti. Ini terutama ditujukan bagi *service* yang secara kondisional menjadi *lazy HAL*. Saat menjadi *lazy HAL*, `oneshot` harus aktif, jika tidak maka `oneshot` harus nonaktif.

`sigstop_on` dan `sigstop_off` akan mengaktifkan atau menonaktifkan fitur `sigstop` untuk *service* yang ditentukan oleh *value* properti. Lihat bagian *Debugging init* di bawah untuk rincian lebih lanjut tentang fitur ini.

## Waktu Boot

`init` mencatat beberapa informasi waktu *boot* ke dalam properti sistem.

`ro.boottime.init`
> Waktu setelah *boot* dalam nanodetik (melalui jam `CLOCK_BOOTTIME`) saat *first stage* `init` mulai berjalan.

`ro.boottime.init.first_stage`
> Durasi dalam nanodetik yang diperlukan untuk menjalankan *first stage*.

`ro.boottime.init.selinux`
> Durasi dalam nanodetik yang diperlukan untuk menjalankan tahap SELinux.

`ro.boottime.init.modules`
> Durasi dalam milidetik yang diperlukan untuk memuat modul *kernel*.

`ro.boottime.init.cold_boot_wait`
> Lama `init` menunggu fase *coldboot* `ueventd` berakhir.

`ro.boottime.<service-name>`
> Waktu setelah *boot* dalam nanodetik (melalui jam `CLOCK_BOOTTIME`) saat *service* pertama kali dijalankan.

## Bootcharting

*Bootchart* menyediakan rincian beban CPU dan I/O seluruh proses untuk keseluruhan sistem. Lihat petunjuk di `https://source.android.com/docs/core/perf/boot-times#bootchart`.

Pada emulator, gunakan opsi `-bootchart <timeout>` untuk melakukan *boot* dengan *bootcharting* aktif selama `<timeout>` detik.

Satu hal yang perlu diperhatikan adalah *bootchart* akan menampilkan `init` seolah mulai berjalan pada `0s`. Anda harus melihat `dmesg` untuk mengetahui kapan *kernel* benar-benar menjalankan `init`.

## Membandingkan Dua Bootchart

Skrip bernama `compare-bootcharts.py` dapat digunakan untuk membandingkan waktu mulai/selesai dari proses terpilih. Skrip `grab-bootchart.sh` yang disebutkan sebelumnya akan menyimpan *tarball bootchart* bernama `bootchart.tgz` di `/tmp/android-bootchart`. Jika dua *tarball* tersebut disimpan di *host machine* pada direktori berbeda, skrip dapat menampilkan selisih *timestamp*. Contohnya:

Penggunaan: `system/core/init/compare-bootcharts.py <base-bootchart-dir> <exp-bootchart-dir>`

```text
process: baseline experiment (delta) - Unit is ms (a jiffy is 10 ms on the system)
------------------------------------
/init: 50 40 (-10)
/system/bin/surfaceflinger: 4320 4470 (+150)
/system/bin/bootanimation: 6980 6990 (+10)
zygote64: 10410 10640 (+230)
zygote: 10410 10640 (+230)
system_server: 15350 15150 (-200)
bootanimation ends at: 33790 31230 (-2560)
```

## Systrace

*Systrace* (`http://developer.android.com/tools/help/systrace.html`) dapat dipakai untuk memperoleh laporan analisis performa saat *boot* pada *build* `userdebug` atau `eng`.

Berikut contoh *trace event* untuk kategori `wm` dan `am`:

```text
$ANDROID_BUILD_TOP/external/chromium-trace/systrace.py \
      wm am --boot
```

Perintah ini akan membuat perangkat melakukan *reboot*. Setelah perangkat *reboot* dan urutan *boot* selesai, laporan *trace* diambil dari perangkat dan ditulis sebagai `trace.html` pada *host* dengan menekan `Ctrl+C`.

Batasan: perekaman *trace event* dimulai setelah properti persisten dimuat, sehingga *trace event* yang muncul sebelum itu tidak terekam. Beberapa *service* seperti `vold`, `surfaceflinger`, dan `servicemanager` terdampak batasan ini karena dijalankan sebelum properti persisten dimuat. Inisialisasi Zygote dan proses hasil *fork* dari Zygote tidak terdampak.

## Debugging Init

Saat *service* berjalan dari `init`, *service* bisa gagal melakukan `execv()`. Ini tidak umum terjadi dan dapat menandakan *error* pada *linker* saat *service* baru dijalankan. *Linker* di Android mencetak log ke `logd` dan `stderr`, sehingga terlihat di `logcat`. Jika *error* terjadi sebelum `logcat` bisa diakses, *option* *service* `stdio_to_kmsg` dapat dipakai untuk mengarahkan log yang dicetak *linker* ke `stderr` menuju `kmsg`, sehingga dapat dibaca lewat *serial port*.

Menjalankan *service* `init` tanpa `init` tidak disarankan karena `init` menyiapkan banyak lingkungan (*user*, *group*, *security label*, *capabilities*, dll.) yang sulit ditiru secara manual.

Jika perlu men-*debug* *service* sejak awal sekali, *option* *service* `sigstop` ditambahkan. *Option* ini akan mengirim `SIGSTOP` ke *service* sesaat sebelum memanggil `exec`. Ini memberi ruang bagi pengembang untuk memasang *debugger*, `strace`, dll. sebelum melanjutkan *service* dengan `SIGCONT`.

*Flag* ini juga dapat dikontrol secara dinamis melalui properti `ctl.sigstop_on` dan `ctl.sigstop_off`.

Berikut contoh men-*debug* `logd` secara dinamis dengan cara di atas:

```text
stop logd
setprop ctl.sigstop_on logd
start logd
ps -e | grep logd
> logd          4343     1   18156   1684 do_signal_stop 538280 T init
gdbclient.py -p 4343
b main
c
c
c
> Breakpoint 1, main (argc=1, argv=0x7ff8c9a488) at system/core/logd/main.cpp:427
```

Berikut contoh melakukan hal yang sama tetapi dengan `strace`:

```text
stop logd
setprop ctl.sigstop_on logd
start logd
ps -e | grep logd
> logd          4343     1   18156   1684 do_signal_stop 538280 T init
strace -p 4343

(Dari shell lain)
kill -SIGCONT 4343

> strace runs
```

## Verifikasi Skrip Init di Host

Skrip `init` diperiksa kebenarannya saat *build time*. Secara khusus, hal-hal berikut diperiksa:

1. Bagian *action*, *service*, dan *import* berformat baik, misalnya tidak ada *action* tanpa baris `on` sebelumnya, dan tidak ada baris asing setelah pernyataan `import`.
2. Semua *command* terpetakan ke kata kunci yang valid dan jumlah argumen berada pada rentang yang benar.
3. Semua *option* *service* valid. Ini lebih ketat dibanding pemeriksaan *command* karena argumen *option* *service* di-*parse* penuh, misalnya UID dan GID harus dapat di-*resolve*.

Ada bagian lain dari skrip `init` yang hanya di-*parse* saat *runtime* sehingga tidak diperiksa saat *build time*, di antaranya:

1. Validitas argumen *command*, misalnya tidak memeriksa apakah *path* berkas benar-benar ada, apakah SELinux mengizinkan operasi tersebut, atau apakah UID dan GID dapat di-*resolve*.
2. Tidak memeriksa apakah suatu *service* ada atau memiliki *domain* SELinux yang valid.
3. Tidak memeriksa apakah suatu *service* belum pernah didefinisikan sebelumnya di skrip `init` lain.

## Urutan Boot Init Awal

Urutan *boot* `init` awal terbagi menjadi tiga tahap: *first stage init*, pengaturan SELinux, dan *second stage init*.

*First stage init* bertanggung jawab menyiapkan kebutuhan paling dasar untuk memuat sisa sistem. Secara khusus ini mencakup me-*mount* `/dev`, `/proc`, me-*mount* partisi *early mount* (yang harus mencakup semua partisi berisi kode sistem, misalnya `system` dan `vendor`), dan memindahkan *mount* `system.img` ke `/` untuk perangkat yang memakai *ramdisk*.

Perhatikan bahwa pada Android Q, `system.img` selalu berisi `TARGET_ROOT_OUT` dan selalu di-*mount* di `/` pada saat *first stage init* selesai. Android Q juga mewajibkan *dynamic partitions* sehingga memerlukan *ramdisk* untuk melakukan *boot* ke Android. *Recovery ramdisk* juga dapat dipakai untuk *boot* ke Android alih-alih *ramdisk* khusus.

*First stage init* memiliki tiga variasi bergantung pada konfigurasi perangkat:

1. Untuk perangkat *system-as-root*, *first stage init* adalah bagian dari `/system/bin/init` dan *symlink* di `/init` mengarah ke `/system/bin/init` demi kompatibilitas mundur. Perangkat ini tidak perlu melakukan apa pun untuk me-*mount* `system.img`, karena secara definisi sudah ter-*mount* sebagai *rootfs* oleh *kernel*.
2. Untuk perangkat dengan *ramdisk*, *first stage init* adalah *executable* statis di `/init`. Perangkat ini me-*mount* `system.img` sebagai `/system` lalu melakukan *switch root* untuk memindahkan *mount* di `/system` ke `/`. Isi *ramdisk* dibebaskan setelah proses *mount* selesai.
3. Untuk perangkat yang memakai *recovery* sebagai *ramdisk*, *first stage init* berada di dalam *init shared* yang terletak di `/init` pada *recovery ramdisk*. Perangkat ini terlebih dahulu melakukan *switch root* ke `/first_stage_ramdisk` untuk menghapus komponen *recovery* dari lingkungan, lalu melanjutkan sama seperti (2). Perhatikan bahwa keputusan untuk *boot* normal ke Android alih-alih ke mode *recovery* dibuat jika `androidboot.force_normal_boot=1` ada pada *kernel commandline*, atau pada *bootconfig* untuk Android S ke atas.

Setelah *first stage init* selesai, proses mengeksekusi `/system/bin/init` dengan argumen `selinux_setup`. Fase ini adalah tempat SELinux secara opsional dikompilasi dan dimuat ke sistem. `selinux.cpp` memuat informasi lebih lanjut mengenai rincian proses ini.

Terakhir, setelah fase tersebut selesai, proses mengeksekusi `/system/bin/init` lagi dengan argumen `second_stage`. Pada titik ini fase utama `init` berjalan dan melanjutkan proses *boot* melalui skrip `init.rc`.
