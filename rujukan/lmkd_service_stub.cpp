#include "lmkd_service.h"

namespace android {
namespace init {

void LmkdRegister(const std::string&, uid_t, pid_t, int) {}
void LmkdUnregister(const std::string&, pid_t) {}

}  // namespace init
}  // namespace android
