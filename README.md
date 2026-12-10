## Partisi system_a.img
```
system_a
├── /apex -->
├── /bin --> /usr/bin
├── /bin.usr-is-merged -->
├── /boot -->
├── /bootstrap-apex -->
├── /data -->
├── /debug-ramdisk -->
├── /dev -->
├── /etc -->
├── /home -->
├── /lib -->  /usr/lib
├── /lib.usr-is-merged -->
├── /linkerconfig -->
├── /media -->
├── /metadata -->
├── /mnt -->
├── /odm -->
├── /odm-dlkm -->
├── /opt -->
├── /proc -->
├── /product -->
├── /root -->
├── /run -->
├── /sbin --> /usr/bin
├── /sbin.usr-is-merged -->
├── /second_stage_resources -->
├── /srv -->
├── /sys -->
├── /system -->
├── /system_dlkm -->
├── /system_ext -->
├── /tmp -->
├── /usr -->
├── /var -->
├── /vendor -->
├── /vendor_dlkm -->
└── /.bash_history -->
```

## rencana init
- Boot.img
```
/boot_signature
/karnel
/karnel_raw
/ramdisk
├── /debug-ramdisk
├── /dev
├── /first-stage-ramdisk
├── /metadata
├── /mnt
├── /prock
├── /second-stage-resources
├── /sys
├── /system
│   └── /etc
│        └── /ramdisk
│             └── /build.prop
│
└── /calon-init-boot
```
#_isi build.prop
```
####################################
# from generate-common-build-props
# These properties identify this partition image.
####################################
ro.product.bootimage.brand=Android
ro.product.bootimage.device=generic_arm64
ro.product.bootimage.manufacturer=unknown
ro.product.bootimage.model=GSI on ARM64
ro.product.bootimage.name=gsi_arm64
ro.bootimage.build.date=Tue Dec 17 06:44:06 UTC 2024
ro.bootimage.build.date.utc=1734417846
ro.bootimage.build.fingerprint=Android/gsi_arm64/generic_arm64:12/SGR1.241104.001.A3/12810852:user/release-keys
ro.bootimage.build.id=SGR1.241104.001.A3
ro.bootimage.build.tags=release-keys
ro.bootimage.build.type=user
ro.bootimage.build.version.incremental=12810852
ro.bootimage.build.version.release=12
ro.bootimage.build.version.release_or_codename=12
ro.bootimage.build.version.sdk=31
# Auto-added by post_process_props.py
persist.sys.usb.config=none
# end of file
```
- system_a
```
system_a
├── /system
│    └── /bin
│         └── /calon-init-system --> exec ke /sbin/init
├── /sbin
│    └── /init #init ini bukan dari saya tapi dari init Linux/roofts
```
## apa saja yang perlu di ubah pada init aosp
- 1.pada boot.img
  tidak ada yang perlu di ubah karena dia langsung menuju ke
  ```
  ├── /system
  │    └── /bin
  │         └── /calon-init-system --> exec ke /sbin/init
  ```
  setelah membaca fstab yang ada di ramdisk vendor_boot.img karena boot.img tidak membawa ramdisk
  # isi di vendor_boot.img
  ```
  /bootconfig
  /dtb
  /vendor_ramdisk01
  ├── /frist-stage-ramdisk
  │    └── /system
  │          ├── /lib
  │          │     ├── /e2fck
  │          │     ├── /linker64
  │          │     ├── /linker_asan64
  │          │     └── /snapuser
  │          │     
  │          └── /lib64
  │          │     ├── /ld-android.so
  │          │     ├── /libbase.so
  │          │     ├── /dan .so lainya
  /vendor_ramdisk02
  ├── /frist-stage-ramdisk
  │    └── /fstab.mt6789
  ```
  # isi di fstab vendor_boot.img
  ```
  # 1 "vendor/mediatek/proprietary/hardware/fstab/mt6789/fstab.in.mt6789"
  # 1 "<built-in>" 1
  # 1 "<built-in>" 3
  # 341 "<built-in>" 3
  # 1 "<command line>" 1
  # 1 "<built-in>" 2
  # 1 "vendor/mediatek/proprietary/hardware/fstab/mt6789/fstab.in.mt6789" 2
  # 172 "vendor/mediatek/proprietary/hardware/fstab/mt6789/fstab.in.mt6789"
  system /system erofs ro wait,slotselect,logical,first_stage_mount,avb_keys=/avb/q-gsi.avbpubkey:/avb/r-gsi.avbpubkey:/avb/s-gsi.avbpubkey
  system /system ext4 ro wait,slotselect,logical,first_stage_mount,avb_keys=/avb/q-gsi.avbpubkey:/avb/r-gsi.avbpubkey:/avb/s-gsi.avbpubkey


  system_ext /system_ext erofs ro wait,slotselect,logical,first_stage_mount,avb_keys=/avb/q-gsi.avbpubkey:/avb/r-gsi.avbpubkey:/avb/s-gsi.avbpubkey
  system_ext /system_ext ext4 ro wait,slotselect,logical,first_stage_mount,avb_keys=/avb/q-gsi.avbpubkey:/avb/r-gsi.avbpubkey:/avb/s-gsi.avbpubkey

  vendor /vendor erofs ro wait,slotselect,logical,first_stage_mount
  vendor /vendor ext4 ro wait,slotselect,logical,first_stage_mount

  product /product erofs ro wait,slotselect,logical,first_stage_mount
  product /product ext4 ro wait,slotselect,logical,first_stage_mount




  vendor_dlkm /vendor_dlkm ext4 ro wait,slotselect,logical,first_stage_mount
  vendor_dlkm /vendor_dlkm erofs ro wait,slotselect,logical,first_stage_mount


  odm_dlkm /odm_dlkm ext4 ro wait,slotselect,logical,first_stage_mount


  /dev/block/by-name/metadata /metadata ext4 noatime,nosuid,nodev,discard wait,check,formattable,first_stage_mount

  /dev/block/by-name/userdata /data f2fs noatime,nosuid,nodev,discard,noflush_merge,fsync_mode=nobarrier,reserve_root=134217,resgid=1065,,inlinecrypt wait,check,formattable,quota,latemount,resize,reservedsize=128m,checkpoint=fs,fileencryption=aes-256-xts:aes-256-cts:v2+inlinecrypt_optimized,keydirectory=/metadata/vold/metadata_encryption,fsverity,sysfs_path=/sys/devices/platform/soc/11270000.ufshci






  /dev/block/by-name/tranfs /tranfs ext4 noatime,nosuid,nodev,noauto_da_alloc,discard wait,check,formattable,nofail,first_stage_mount



  /dev/block/by-name/protect1 /mnt/vendor/protect_f ext4 noatime,nosuid,nodev,noauto_da_alloc,commit=1,nodelalloc wait,check,formattable
  /dev/block/by-name/protect2 /mnt/vendor/protect_s ext4 noatime,nosuid,nodev,noauto_da_alloc,commit=1,nodelalloc wait,check,formattable
  /dev/block/by-name/nvdata /mnt/vendor/nvdata ext4 noatime,nosuid,nodev,noauto_da_alloc,commit=1,nodelalloc wait,check,formattable
  /dev/block/by-name/nvcfg /mnt/vendor/nvcfg ext4 noatime,nosuid,nodev,noauto_da_alloc,commit=1,nodelalloc wait,check,formattable


  /dev/block/by-name/persist /mnt/vendor/persist ext4 noatime,nosuid,nodev,noauto_da_alloc,commit=1,nodelalloc wait,check,formattable





  /devices/platform/soc/11240000.mmc* auto auto defaults voldmanaged=sdcard1:auto,encryptable=userdata
  /devices/platform/soc/soc:odm/11230000.msdc* auto auto defaults voldmanaged=sdcard1:auto,encryptable=userdata


  /devices/platform/soc/mt_usb* auto vfat defaults voldmanaged=usbotg:auto,encryptable=userdata


  /dev/block/by-name/frp /persistent emmc defaults defaults

  /dev/block/by-name/nvram /nvram emmc defaults defaults
  /dev/block/by-name/proinfo /proinfo emmc defaults defaults
  /dev/block/by-name/lk1 /lk1 emmc defaults defaults
  /dev/block/by-name/bootloader2 /bootloader2 emmc defaults defaults
  /dev/block/by-name/para /para emmc defaults defaults
  /dev/block/by-name/misc /misc emmc defaults defaults




  /dev/block/by-name/boot /boot emmc defaults first_stage_mount,nofail,slotselect





  /dev/block/by-name/vbmeta_vendor /vbmeta_vendor emmc defaults first_stage_mount,nofail,slotselect
  /dev/block/by-name/vbmeta_system /vbmeta_system emmc defaults first_stage_mount,nofail,slotselect

  /dev/block/by-name/logo /logo emmc defaults defaults
  /dev/block/by-name/expdb /expdb emmc defaults defaults
  /dev/block/by-name/seccfg /seccfg emmc defaults defaults

  /dev/block/by-name/tee1 /tee1 emmc defaults defaults
  /dev/block/by-name/tee2 /tee2 emmc defaults defaults


  /dev/block/by-name/scp1 /scp1 emmc defaults defaults
  /dev/block/by-name/scp2 /scp2 emmc defaults defaults


  /dev/block/by-name/sspm1 /sspm1 emmc defaults defaults
  /dev/block/by-name/sspm2 /sspm2 emmc defaults defaults


  /dev/block/by-name/dpm1 /dpm1 emmc defaults defaults
  /dev/block/by-name/dpm2 /dpm2 emmc defaults defaults

  /dev/block/by-name/mcupm1 /mcupm1 emmc defaults defaults
  /dev/block/by-name/mcupm2 /mcupm2 emmc defaults defaults



  /dev/block/by-name/md1img /md1img emmc defaults defaults
  /dev/block/by-name/md1dsp /md1dsp emmc defaults defaults
  /dev/block/by-name/md1arm7 /md1arm7 emmc defaults defaults
  /dev/block/by-name/md3img /md3img emmc defaults defaults





  /dev/block/by-name/gz1 /gz1 emmc defaults defaults
  /dev/block/by-name/gz2 /gz2 emmc defaults defaults
  /dev/block/by-name/ccu /ccu emmc defaults defaults
  /dev/block/by-name/vcp /vcp emmc defaults defaults
  /dev/block/by-name/gpueb /gpueb emmc defaults defaults
  /dev/block/by-name/mcf_ota /mcf_ota emmc defaults defaults
  /dev/block/by-name/vendor_boot /vendor_boot emmc defaults defaults
  /dev/block/by-name/mvpu_algo1 /mvpu_algo1 emmc defaults defaults
  /dev/block/by-name/mvpu_algo2 /mvpu_algo2 emmc defaults defaults
  /dev/block/by-name/apusys1 /apusys1 emmc defaults defaults
  /dev/block/by-name/apusys2 /apusys2 emmc defaults defaults

  /dev/block/by-name/spmfw /spmfw emmc defaults defaults







  /dev/block/by-name/pi_img /pi_img emmc defaults defaults
  /dev/block/by-name/boot_para /boot_para emmc defaults defaults
  /dev/block/by-name/odmdtbo /odmdtbo emmc defaults defaults
  /dev/block/by-name/dtbo /dtbo emmc defaults defaults
  
  /dev/block/by-name/otp /otp emmc defaults defaults


  /dev/block/by-name/vbmeta /vbmeta emmc defaults defaults




  /dev/block/by-name/tkv /tkv emmc defaults defaults





  tr_mi /tr_mi ext4 ro wait,slotselect,logical,first_stage_mount,nofail
  tr_theme /tr_theme ext4 ro wait,slotselect,logical,first_stage_mount,nofail
  tr_region /tr_region ext4 ro wait,slotselect,logical,first_stage_mount,nofail
  tr_company /tr_company ext4 ro wait,slotselect,logical,first_stage_mount,nofail
  tr_carrier /tr_carrier ext4 ro wait,slotselect,logical,first_stage_mount,nofail

  tr_product /tr_product erofs ro wait,slotselect,logical,first_stage_mount,nofail
  tr_preload /tr_preload erofs ro wait,slotselect,logical,first_stage_mount,nofail
    
  tr_mi /tr_mi erofs ro wait,slotselect,logical,first_stage_mount,nofail
  tr_theme /tr_theme erofs ro wait,slotselect,logical,first_stage_mount,nofail
  tr_region /tr_region erofs ro wait,slotselect,logical,first_stage_mount,nofail
  tr_company /tr_company erofs ro wait,slotselect,logical,first_stage_mount,nofail
  tr_carrier /tr_carrier erofs ro wait,slotselect,logical,first_stage_mount,nofail

  tr_product /tr_product ext4 ro wait,slotselect,logical,first_stage_mount,nofail
  tr_preload /tr_preload ext4 ro wait,slotselect,logical,first_stage_mount,nofail
  ```
  - lalu ke system jika boot normal setelah partisi termount boot
  - # apa saja yang akan saya lakukan di init ini
    - 1. saya akan memutus di tahap tengah di init system_a setelah frist-stage selesai dan mengalihkan ke /system/bin/init pada tahap pertama lalu setelah tahap melakukan tahap slinux saya akan menyisipkan arahan membaca init.rc (yang saya buat) dan ke exec yang pada awalnya ke /system/bin/init lagi (atau tahap ke dua) ini saya alihkan ke /sbin/init
      2. Saya akan memaksakan slinux yang di gunakan partisi di super.imh menjadi Linux
      3. 
      
  
# Rencana init.rc yang akan di baca init (elf)
 - letak path sumber init.rc
   ```
   ├── /etc
   │    └── /ubuntu-init.rc
   ```
 - apa isinya
   ```
   mkdir /data 0755
   mount ext4 /dev/block/sdc67 /data noatime
   mkdir /data/var 0755
   mkdir /data/home 0755
   exec /usr/bin/cp -an /usr/share/ubuntu-seed/var/. /data/var/
   exec /usr/bin/cp -an /usr/share/ubuntu-seed/home/. /data/home/
   mount none /data/var /var bind
   mount none /data/home /home bind
   mkdir /data/overlay 0755
   mkdir /data/overlay/usr 0755
   mkdir /data/overlay/usr/upper 0755
   mkdir /data/overlay/usr/work 0755
   mkdir /data/overlay/etc 0755
   mkdir /data/overlay/etc/upper 0755
   mkdir /data/overlay/etc/work 0755
   mount overlay overlay /usr lowerdir=/usr,upperdir=/data/overlay/usr/upper,workdir=/data/overlay/usr/work
   mount overlay overlay /etc lowerdir=/etc,upperdir=/data/overlay/etc/upper,workdir=/data/overlay/etc/work
   ```
# 
