#include <string>

#include "../ekg/src/core/wifi_form.h"
#include "check.h"

namespace {

using ekg::parseWifiForm;

const ekg::WifiCredentials kNothingSaved;

std::string errorFor(const std::string& body) { return parseWifiForm(body, kNothingSaved).error; }

std::string ipError(const std::string& address, const std::string& router, const std::string& subnet) {
  return ekg::checkIpSettings({address, router, subnet});
}

void testReadsForm() {
  const auto form = parseWifiForm(
      "name=Caf%C3%A9+%26+Home&password=a%2Bb%3Dc%25+123&address=192.168.1.50&router=192.168.1.1&subnet=255.255.255.0",
      kNothingSaved);
  check(form.error.empty(), "accepts a complete form");
  check(form.credentials.name == "Caf\xC3\xA9 & Home", "decodes special characters in the name");
  check(form.credentials.password == "a+b=c% 123", "decodes special characters in the password");
  check(form.credentials.ip.address == "192.168.1.50" && form.credentials.ip.router == "192.168.1.1", "reads the fixed address");
}

void testAutomaticAddress() {
  const auto form = parseWifiForm("name=Home&password=12345678&address=&router=192.168.1.1&subnet=255.255.255.0", kNothingSaved);
  check(form.error.empty() && form.credentials.ip.automatic(), "an empty address means automatic");
  check(form.credentials.ip.router.empty(), "ignores the router for an automatic address");
}

void testRejectsBadForms() {
  check(!errorFor("").empty(), "rejects an empty form");
  check(!errorFor("name=&password=12345678").empty(), "rejects an empty name");
  check(!errorFor("name=" + std::string(33, 'a')).empty(), "rejects a name that is too long");
  check(!errorFor("name=Home&password=short").empty(), "rejects a short password");
  check(!errorFor("name=Home%2").empty(), "rejects a cut-off escape");
  check(!errorFor("name=Home%zz").empty(), "rejects an invalid escape");
  check(!errorFor("name=Home%00x").empty(), "rejects a zero byte");
  check(!errorFor("name=Home&address=abc").empty(), "rejects an invalid address");
  check(!errorFor("username=Home").empty(), "does not confuse similar field names");
}

void testSavedPassword() {
  const ekg::WifiCredentials saved = {"Home", "saved-password"};
  check(parseWifiForm("name=Home&password=", saved).credentials.password == "saved-password", "keeps the saved password");
  check(parseWifiForm("name=Home&password=new-password", saved).credentials.password == "new-password", "replaces the saved password");
  check(parseWifiForm("name=Other&password=", saved).credentials.password.empty(), "never reuses it for another Wi-Fi");
}

void testParseIpv4() {
  uint32_t value = 0;
  check(ekg::parseIpv4("192.168.1.50", value) && value == 0xC0A80132, "parses an address");
  for (const char* text : {"", "1.2.3", "1.2.3.4.5", "1.2.3.256", "1.2.3.", ".1.2.3", "1..2.3", "1.2.3.4 ", " 1.2.3.4",
                           "01.2.3.4", "1.2.3.-4", "1.2.3.0004", "a.b.c.d"}) {
    check(!ekg::parseIpv4(text, value), ("rejects \"" + std::string(text) + "\"").c_str());
  }
}

void testIpSettings() {
  const char* mask = "255.255.255.0";
  check(ipError("", "", "").empty(), "accepts automatic");
  check(ipError("192.168.1.50", "192.168.1.1", mask).empty(), "accepts 192.168.x.x");
  check(ipError("10.0.5.7", "10.0.0.1", "255.255.0.0").empty(), "accepts 10.x.x.x with a larger network");
  check(ipError("172.16.0.9", "172.16.0.1", mask).empty(), "accepts 172.16.x.x");
  check(!ipError("192.168.2.50", "192.168.1.1", mask).empty(), "rejects an address outside the router's network");
  check(!ipError("192.168.1.1", "192.168.1.1", mask).empty(), "rejects the router's own address");
  check(!ipError("192.168.1.0", "192.168.1.1", mask).empty(), "rejects the network address");
  check(!ipError("192.168.1.255", "192.168.1.1", mask).empty(), "rejects the broadcast address");
  check(!ipError("8.8.8.50", "8.8.8.1", mask).empty(), "rejects a public address");
  check(!ipError("192.168.1.50", "", mask).empty(), "rejects a missing router");
  for (const char* subnet : {"", "0.0.0.0", "255.0.255.0", "255.255.255.255", "0.0.0.255"}) {
    check(!ipError("192.168.1.50", "192.168.1.1", subnet).empty(), ("rejects subnet \"" + std::string(subnet) + "\"").c_str());
  }
}

void testJson() {
  check(ekg::jsonString("a\"b\\c\n") == "\"a\\\"b\\\\c\\u000a\"", "escapes network names for JSON");
}

}  // namespace

int main() {
  testReadsForm();
  testAutomaticAddress();
  testRejectsBadForms();
  testSavedPassword();
  testParseIpv4();
  testIpSettings();
  testJson();
  return finish();
}
