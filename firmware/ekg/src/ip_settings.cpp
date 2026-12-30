#include "ip_settings.h"

namespace ekg {
namespace {

bool isPrivate(uint32_t address) {
  return (address >> 24) == 10 || (address >> 20) == 0xAC1 || (address >> 16) == 0xC0A8;
}

bool isUsableSubnet(uint32_t subnet) {
  const uint32_t hostBits = ~subnet;
  const bool contiguous = (hostBits & (hostBits + 1)) == 0;
  return contiguous && subnet >= 0xFF000000 && hostBits >= 3;
}

}  // namespace

bool parseIpv4(const std::string& text, uint32_t& value) {
  uint32_t result = 0;
  size_t position = 0;
  for (int part = 0; part < 4; ++part) {
    if (part > 0 && (position >= text.size() || text[position++] != '.')) return false;
    const size_t start = position;
    uint32_t number = 0;
    while (position < text.size() && text[position] >= '0' && text[position] <= '9' && position - start < 3) {
      number = number * 10 + static_cast<uint32_t>(text[position++] - '0');
    }
    const size_t digits = position - start;
    if (digits == 0 || number > 255 || (digits > 1 && text[start] == '0')) return false;
    result = (result << 8) | number;
  }
  if (position != text.size()) return false;
  value = result;
  return true;
}

std::string checkIpSettings(const IpSettings& settings) {
  if (settings.automatic()) return "";

  uint32_t address = 0;
  uint32_t router = 0;
  uint32_t subnet = 0;
  if (!parseIpv4(settings.address, address)) return "The IP address must look like 192.168.1.50.";
  if (!parseIpv4(settings.router, router)) return "The router address must look like 192.168.1.1.";
  if (!parseIpv4(settings.subnet, subnet) || !isUsableSubnet(subnet)) {
    return "The subnet mask must look like 255.255.255.0.";
  }
  if (!isPrivate(address)) return "The IP address must be a home network address, such as 192.168.1.50.";
  if ((address & subnet) != (router & subnet)) return "The IP address must be in the same network as the router.";
  if (address == router) return "The IP address is already used by the router.";
  const uint32_t host = address & ~subnet;
  if (host == 0 || host == ~subnet) return "This IP address is reserved. Choose a different last number.";
  return "";
}

}  // namespace ekg
