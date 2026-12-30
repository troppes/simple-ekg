#include "wifi_network.h"

#include <ESPmDNS.h>
#include <Preferences.h>
#include <WiFi.h>
#include <esp_netif.h>
#include <esp_netif_net_stack.h>
#include <lwip/etharp.h>

namespace ekg {
namespace {

constexpr char kHostname[] = "ekg";
constexpr char kHotspotName[] = "EKG";
constexpr int kSearchAttempts = 2;
constexpr uint32_t kSearchMsPerChannel = 50;
constexpr uint32_t kConnectTimeoutMs = 20000;
constexpr int kRouterAttempts = 15;
constexpr uint32_t kRouterAttemptMs = 200;

constexpr char kStorage[] = "network";
constexpr char kNameKey[] = "wifi-name";
constexpr char kPasswordKey[] = "wifi-password";
constexpr char kAddressKey[] = "ip-address";
constexpr char kRouterKey[] = "ip-router";
constexpr char kSubnetKey[] = "ip-subnet";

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

IPAddress toIpAddress(const std::string& text) {
  IPAddress address;
  address.fromString(text.c_str());
  return address;
}

struct RouterQuery {
  esp_netif_t* interface;
  ip4_addr_t router;
};

esp_err_t queryRouter(void* context) {
  auto* query = static_cast<RouterQuery*>(context);
  auto* interface = static_cast<netif*>(esp_netif_get_netif_impl(query->interface));
  eth_addr* hardwareAddress = nullptr;
  const ip4_addr_t* address = nullptr;
  if (etharp_find_addr(interface, &query->router, &hardwareAddress, &address) >= 0) return ESP_OK;
  etharp_request(interface, &query->router);
  return ESP_ERR_NOT_FOUND;
}

// With a fixed address, Wi-Fi reports success even if the address doesn't fit the network.
bool routerAnswers(const std::string& router) {
  RouterQuery query = {WiFi.STA.netif(), {}};
  query.router.addr = static_cast<uint32_t>(toIpAddress(router));
  for (int attempt = 0; attempt < kRouterAttempts; ++attempt) {
    if (esp_netif_tcpip_exec(queryRouter, &query) == ESP_OK) return true;
    delay(kRouterAttemptMs);
  }
  return false;
}

bool joinWifi(const WifiCredentials& credentials) {
  if (!credentials.ip.automatic()) {
    const IPAddress router = toIpAddress(credentials.ip.router);
    if (!WiFi.config(toIpAddress(credentials.ip.address), router, toIpAddress(credentials.ip.subnet), router)) return false;
  }
  WiFi.begin(credentials.name.c_str(), credentials.password.empty() ? nullptr : credentials.password.c_str());
  return WiFi.waitForConnectResult(kConnectTimeoutMs) == WL_CONNECTED;
}

// Returns a message for the user, or an empty string on success.
std::string connect(const WifiCredentials& credentials) {
  if (!findWifi(credentials.name)) return "The saved Wi-Fi was not found.";
  Serial.println("# found, connecting");
  if (!joinWifi(credentials)) return "Could not connect to the saved Wi-Fi. Check the password.";
  if (!credentials.ip.automatic() && !routerAnswers(credentials.ip.router)) {
    return "The router did not answer. Check the fixed IP address and router address.";
  }
  return "";
}

// Open on purpose: the device must be usable without a computer to look up a password.
bool openHotspot() {
  WiFi.disconnect();
  WiFi.mode(WIFI_AP);
  return WiFi.softAP(kHotspotName);
}

}  // namespace

void WifiNetwork::start() {
  WiFi.persistent(false);
  WiFi.setHostname(kHostname);
  WiFi.setSleep(false);  // power saving delays the live view by up to a second

  const WifiCredentials credentials = savedWifi();
  if (!credentials.name.empty()) {
    Serial.printf("# searching for Wi-Fi \"%s\"\n", credentials.name.c_str());
    problem_ = connect(credentials);
    if (problem_.empty()) {
      mode_ = NetworkMode::Wifi;
    } else {
      Serial.printf("# %s Opening the hotspot instead.\n", problem_.c_str());
    }
  }
  if (mode_ == NetworkMode::Offline && openHotspot()) mode_ = NetworkMode::Hotspot;

  if (mode_ != NetworkMode::Offline && MDNS.begin(kHostname)) {
    MDNS.addService("http", "tcp", 80);
  } else {
    Serial.println("# http://ekg.local is not available");
  }
}

NetworkStatus WifiNetwork::status() const {
  switch (mode_) {
    case NetworkMode::Wifi:
      return {mode_, WiFi.SSID().c_str(), WiFi.localIP().toString().c_str()};
    case NetworkMode::Hotspot:
      return {mode_, kHotspotName, WiFi.softAPIP().toString().c_str(), problem_};
    case NetworkMode::Offline:
      break;
  }
  return {};
}

std::vector<NearbyWifi> WifiNetwork::nearbyWifis() {
  std::vector<NearbyWifi> wifis;
  const int found = WiFi.scanNetworks();
  for (int i = 0; i < found; ++i) {
    wifis.push_back({WiFi.SSID(i).c_str(), static_cast<int>(WiFi.RSSI(i)), WiFi.encryptionType(i) != WIFI_AUTH_OPEN});
  }
  WiFi.scanDelete();
  return wifis;
}

WifiCredentials WifiNetwork::savedWifi() const {
  return {load(kNameKey), load(kPasswordKey), {load(kAddressKey), load(kRouterKey), load(kSubnetKey)}};
}

bool WifiNetwork::saveWifi(const WifiCredentials& credentials) {
  return store(kPasswordKey, credentials.password) && store(kAddressKey, credentials.ip.address) &&
         store(kRouterKey, credentials.ip.router) && store(kSubnetKey, credentials.ip.subnet) &&
         store(kNameKey, credentials.name);
}

bool WifiNetwork::forgetWifi() {
  Preferences storage;
  if (!storage.begin(kStorage)) return false;
  for (const char* key : {kNameKey, kPasswordKey, kAddressKey, kRouterKey, kSubnetKey}) {
    if (storage.isKey(key) && !storage.remove(key)) return false;
  }
  return true;
}

}  // namespace ekg
