#include "wifi_credentials.h"

#include <algorithm>
#include <cctype>

namespace ekg {
namespace {

constexpr size_t kMaxNameBytes = 32;
constexpr size_t kMinPasswordLength = 8;
constexpr size_t kMaxPasswordLength = 63;
constexpr size_t kHexKeyLength = 64;

}  // namespace

bool isValidWifiName(const std::string& name) {
  return !name.empty() && name.size() <= kMaxNameBytes;
}

bool isValidWifiPassword(const std::string& password) {
  if (password.empty()) return true;
  if (password.size() == kHexKeyLength) {
    return std::all_of(password.begin(), password.end(), [](unsigned char c) { return std::isxdigit(c) != 0; });
  }
  return password.size() >= kMinPasswordLength && password.size() <= kMaxPasswordLength;
}

}  // namespace ekg
