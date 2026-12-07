// compat/waitprop.cpp
// WaitForProperty untuk glibc: di libbase hanya ada di cabang __BIONIC__.
#include <chrono>
#include <string>
#include <thread>

namespace android {
namespace base {

std::string GetProperty(const std::string& key, const std::string& default_value);

bool WaitForProperty(const std::string& key, const std::string& expected_value,
                     std::chrono::milliseconds relative_timeout) {
  const bool tanpa_batas = relative_timeout == std::chrono::milliseconds::max();
  const auto batas = std::chrono::steady_clock::now() +
                     (tanpa_batas ? std::chrono::milliseconds(0) : relative_timeout);
  while (true) {
    if (GetProperty(key, "") == expected_value) return true;
    if (!tanpa_batas && std::chrono::steady_clock::now() >= batas) return false;
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }
}

}  // namespace base
}  // namespace android
