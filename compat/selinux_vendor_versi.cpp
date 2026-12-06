// compat/selinux_vendor_versi.cpp
// Padanan SelinuxGetVendorAndroidVersion() dari selinux.cpp AOSP (tahap kedua).
// Dipakai util.cpp (first stage) untuk membandingkan versi vendor dengan
// __ANDROID_API_Q__ dan __ANDROID_API_R__.
//
// Perilaku: baca versi dari plat_sepolicy_vers.txt (odm lebih dulu, lalu vendor),
// "31.0" -> 31. Tanpa berkas -> __ANDROID_API_FUTURE__.
#include <ctype.h>

#include <fstream>
#include <string>

#include <android/api-level.h>

namespace android {
namespace init {

static int baca_versi(const char* jalur) {
    std::ifstream f(jalur);
    if (!f.is_open()) return -1;
    std::string baris;
    if (!std::getline(f, baris)) return -1;

    int nilai = 0;
    bool ada = false;
    for (char c : baris) {
        if (!isdigit(static_cast<unsigned char>(c))) break;
        nilai = nilai * 10 + (c - '0');
        ada = true;
    }
    return ada ? nilai : -1;
}

int SelinuxGetVendorAndroidVersion() {
    static const int versi = [] {
        static const char* const jalur[] = {
            "/odm/etc/selinux/plat_sepolicy_vers.txt",
            "/vendor/etc/selinux/plat_sepolicy_vers.txt",
        };
        for (const char* j : jalur) {
            int v = baca_versi(j);
            if (v >= 0) return v;
        }
        return static_cast<int>(__ANDROID_API_FUTURE__);
    }();
    return versi;
}

}  // namespace init
}  // namespace android
