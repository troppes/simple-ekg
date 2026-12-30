#include "wifi_form.h"

#include <algorithm>
#include <cstdio>

namespace ekg {
namespace {

int hexDigit(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

bool urlDecode(const std::string& text, std::string& decoded) {
  std::string result;
  for (size_t i = 0; i < text.size(); ++i) {
    if (text[i] == '+') {
      result += ' ';
    } else if (text[i] == '%') {
      const int high = i + 2 < text.size() ? hexDigit(text[i + 1]) : -1;
      const int low = i + 2 < text.size() ? hexDigit(text[i + 2]) : -1;
      if (high < 0 || low < 0 || (high == 0 && low == 0)) return false;
      result += static_cast<char>(high * 16 + low);
      i += 2;
    } else {
      result += text[i];
    }
  }
  decoded = result;
  return true;
}

bool readField(const std::string& body, const std::string& name, std::string& value) {
  size_t start = 0;
  while (start <= body.size()) {
    const size_t end = std::min(body.find('&', start), body.size());
    const size_t equals = body.find('=', start);
    if (equals < end && body.compare(start, equals - start, name) == 0) {
      return urlDecode(body.substr(equals + 1, end - equals - 1), value);
    }
    start = end + 1;
  }
  return true;
}

}  // namespace

WifiForm parseWifiForm(const std::string& body, const WifiCredentials& saved) {
  WifiCredentials entered;
  if (!readField(body, "name", entered.name) || !readField(body, "password", entered.password) ||
      !readField(body, "address", entered.ip.address) || !readField(body, "router", entered.ip.router) ||
      !readField(body, "subnet", entered.ip.subnet)) {
    return {{}, "The form could not be read. Please try again."};
  }
  if (entered.ip.automatic()) entered.ip = {};
  if (entered.password.empty() && entered.name == saved.name) entered.password = saved.password;

  if (entered.name.empty()) return {{}, "Choose a Wi-Fi or type its name."};
  if (!isValidWifiName(entered.name)) return {{}, "The Wi-Fi name is too long."};
  if (!isValidWifiPassword(entered.password)) return {{}, "The password must have 8 to 63 characters."};
  const std::string ipError = checkIpSettings(entered.ip);
  if (!ipError.empty()) return {{}, ipError};
  return {entered, ""};
}

std::string jsonString(const std::string& text) {
  std::string result = "\"";
  for (const char c : text) {
    if (c == '"' || c == '\\') {
      result += '\\';
      result += c;
    } else if (static_cast<unsigned char>(c) < 0x20) {
      char escaped[7];
      std::snprintf(escaped, sizeof(escaped), "\\u%04x", static_cast<unsigned char>(c));
      result += escaped;
    } else {
      result += c;
    }
  }
  return result + "\"";
}

}  // namespace ekg
