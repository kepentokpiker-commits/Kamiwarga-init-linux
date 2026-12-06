// compat/selinux_vendor_versi.cpp
// Padanan SelinuxGetVendorAndroidVersion() dari selinux.cpp AOSP (tahap kedua).
// Dipakai util.cpp (first stage) untuk membandingkan versi vendor dengan
// __ANDROID_API_Q__ dan __ANDROID_API_R__.
//
// Mengikuti selinux.cpp AOSP 16:
//   - perangkat tanpa kebijakan terpisah (tidak ada plat_sepolicy.cil) -> FUTURE
//   - versi dibaca dari baris pertama /vendor/etc/selinux/plat_sepolicy_vers.txt
//     ("31.0" -> 31)
//   - gagal membaca atau mengurai -> berhenti (AOSP: LOG(FATAL))
// Cabang Microdroid (IsMicrodroid) tidak disertakan.
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include <fstream>
#include <string>

#include <android/api-level.h>

namespace android {
namespace init {

static const char kPlatPolicyCil[] = "/system/etc/selinux/plat_sepolicy.cil";
static const char kVendorVersi[] = "/vendor/etc/selinux/plat_sepolicy_vers.txt";

static bool IsSplitPolicyDevice() {
    return access(kPlatPolicyCil, R_OK) != -1;
}

[[noreturn]] static void Fatal(const char* pesan, const std::string& rinci) {
    fprintf(stderr, "init: FATAL: %s%s%s\n", pesan, rinci.empty() ? "" : ": ", rinci.c_str());
    abort();
}

int SelinuxGetVendorAndroidVersion() {
    static const int versi = [] {
        if (!IsSplitPolicyDevice()) {
            // Bukan perangkat Treble: dianggap selalu di platform terbaru.
            return static_cast<int>(__ANDROID_API_FUTURE__);
        }

        std::string teks;
        {
            std::ifstream f(kVendorVersi);
            if (!f.is_open() || !std::getline(f, teks) || teks.empty()) {
                Fatal("Could not read vendor SELinux version", kVendorVersi);
            }
        }

        std::string mayor = teks.substr(0, teks.find('.'));
        if (mayor.empty()) Fatal("Failed to parse the vendor sepolicy major version", teks);
        char* akhir = nullptr;
        long nilai = strtol(mayor.c_str(), &akhir, 10);
        if (akhir == mayor.c_str() || *akhir != '\0' || nilai < 0 || nilai > 100000) {
            Fatal("Failed to parse the vendor sepolicy major version", mayor);
        }
        return static_cast<int>(nilai);
    }();
    return versi;
}

}  // namespace init
}  // namespace android
