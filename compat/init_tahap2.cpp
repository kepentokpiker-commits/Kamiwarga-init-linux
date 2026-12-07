// compat/init_tahap2.cpp - entry point biner tahap tengah
#include <android-base/logging.h>

void tahap_selinux(bool permissive);

int main(int, char** argv) {
    android::base::InitLogging(argv, &android::base::KernelLogger);
    tahap_selinux(/*permissive=*/true);  // mulai permissive; ubah ke false setelah boot terbukti
    return 1;
}
