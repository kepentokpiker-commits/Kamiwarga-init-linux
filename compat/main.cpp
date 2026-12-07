#include <string.h>
#include "first_stage_init.h"

void tahap_selinux(bool permissive);

int main(int argc, char** argv) {
    if (argc > 1 && strcmp(argv[1], "selinux_setup") == 0) {
        tahap_selinux(/*permissive=*/true);  // ubah ke false setelah boot terbukti
        return 1;                            // hanya sampai sini jika execv gagal
    }
    return android::init::FirstStageMain(argc, argv);
}
