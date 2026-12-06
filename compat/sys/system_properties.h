// compat/sys/system_properties.h
// Stub <sys/system_properties.h> bionic untuk glibc. Hanya konstanta; sistem
// properti bionic tidak ada di init glibc (first stage tidak memakainya).
// Kalau kompilasi meminta __system_property_*, jangan tambahkan di sini tanpa
// memutuskan dulu bagaimana properti ditangani.
#ifndef COMPAT_SYS_SYSTEM_PROPERTIES_H
#define COMPAT_SYS_SYSTEM_PROPERTIES_H

#define PROP_NAME_MAX 32
#define PROP_VALUE_MAX 92

#endif
