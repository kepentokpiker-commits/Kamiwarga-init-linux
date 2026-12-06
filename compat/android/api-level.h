// compat/android/api-level.h
// Pengganti <android/api-level.h> bionic untuk glibc.
// Nilai level API perangkat bisa diatur dengan -DCOMPAT_DEVICE_API_LEVEL=<angka>.
#ifndef COMPAT_ANDROID_API_LEVEL_H
#define COMPAT_ANDROID_API_LEVEL_H

#ifdef __cplusplus
extern "C" {
#endif

#define __ANDROID_API_FUTURE__ 10000
#define __ANDROID_API_J__ 16
#define __ANDROID_API_J_MR1__ 17
#define __ANDROID_API_J_MR2__ 18
#define __ANDROID_API_K__ 19
#define __ANDROID_API_L__ 21
#define __ANDROID_API_L_MR1__ 22
#define __ANDROID_API_M__ 23
#define __ANDROID_API_N__ 24
#define __ANDROID_API_N_MR1__ 25
#define __ANDROID_API_O__ 26
#define __ANDROID_API_O_MR1__ 27
#define __ANDROID_API_P__ 28
#define __ANDROID_API_Q__ 29
#define __ANDROID_API_R__ 30
#define __ANDROID_API_S__ 31
#define __ANDROID_API_S_V2__ 32
#define __ANDROID_API_T__ 33
#define __ANDROID_API_U__ 34
#define __ANDROID_API_V__ 35
#define __ANDROID_API_BAKLAVA__ 36

#ifndef __ANDROID_API__
#define __ANDROID_API__ __ANDROID_API_FUTURE__
#endif

#ifndef COMPAT_DEVICE_API_LEVEL
#define COMPAT_DEVICE_API_LEVEL __ANDROID_API_BAKLAVA__
#endif

static inline int android_get_application_target_sdk_version(void) {
    return __ANDROID_API_FUTURE__;
}

static inline int android_get_device_api_level(void) {
    return COMPAT_DEVICE_API_LEVEL;
}

#ifdef __cplusplus
}
#endif

#endif
