#include "device_network.h"

#include <ESPmDNS.h>
#include <Preferences.h>
#include <WiFi.h>

namespace ekg {
namespace {

constexpr char kHostname[] = "ekg";
constexpr char kHotspotName[] = "EKG";
constexpr int kSearchAttempts = 2;
constexpr uint32_t kSearchMsPerChannel = 50;
constexpr uint32_t kConnectTimeoutMs = 20000;

constexpr char kStorage[] = "network";
constexpr char kNameKey[] = "wifi-name";
constexpr char kPasswordKey[] = "wifi-password";

NetworkMode mode = NetworkMode::Offline;

std::string load(const char* key) {
  Preferences storage;
  if (!storage.begin(kStorage) || !storage.isKey(key)) return "";
  return storage.getString(key).c_str();
}

bool store(const char* key, const std::string& value) {
  Preferences storage;
  if (!storage.begin(kStorage)) return false;
  storage.putString(key, value.c_str());
  return storage.isKey(key) && value == storage.getString(key).c_str();
}

bool findWifi(const std::string& name) {
  WiFi.mode(WIFI_STA);
  for (int attempt = 0; attempt < kSearchAttempts; ++attempt) {
    const int found = WiFi.scanNetworks(false, true, false, kSearchMsPerChannel, 0, name.c_str());
    WiFi.scanDelete();
    if (found > 0) return true;
  }
  return false;
}

bool joinWifi(const WifiCredentials& credentials) {
  WiFi.begin(credentials.name.c_str(), credentials.password.empty() ? nullptr : credentials.password.c_str());
  return WiFi.waitForConnectResult(kConnectTimeoutMs) == WL_CONNECTED;
}

// Open on purpose: the device must be usable without a computer to look up a password.
bool openHotspot() {
  WiFi.disconnect();
  WiFi.mode(WIFI_AP);
  return WiFi.softAP(kHotspotName);
}

}  // namespace

void startNetwork() {
  WiFi.persistent(false);
  WiFi.setHostname(kHostname);

  const WifiCredentials credentials = {load(kNameKey), load(kPasswordKey)};
  if (!credentials.name.empty()) {
    Serial.printf("# searching for Wi-Fi \"%s\"\n", credentials.name.c_str());
    if (!findWifi(credentials.name)) {
      Serial.println("# not found, opening the hotspot instead");
    } else {
      Serial.println("# found, connecting");
      if (joinWifi(credentials)) {
        mode = NetworkMode::Wifi;
      } else {
        Serial.println("# could not connect, opening the hotspot instead");
      }
    }
  }
  if (mode == NetworkMode::Offline && openHotspot()) mode = NetworkMode::Hotspot;

  if (mode != NetworkMode::Offline && MDNS.begin(kHostname)) {
    MDNS.addService("http", "tcp", 80);
  } else {
    Serial.println("# http://ekg.local is not available");
  }
}

NetworkStatus networkStatus() {
  switch (mode) {
    case NetworkMode::Wifi:
      return {mode, WiFi.SSID().c_str(), WiFi.localIP().toString().c_str()};
    case NetworkMode::Hotspot:
      return {mode, kHotspotName, WiFi.softAPIP().toString().c_str()};
    case NetworkMode::Offline:
      break;
  }
  return {};
}

bool saveWifi(const WifiCredentials& credentials) {
  return store(kPasswordKey, credentials.password) && store(kNameKey, credentials.name);
}

bool forgetWifi() {
  Preferences storage;
  if (!storage.begin(kStorage)) return false;
  storage.remove(kNameKey);
  storage.remove(kPasswordKey);
  return !storage.isKey(kNameKey) && !storage.isKey(kPasswordKey);
}

}  // namespace ekg
