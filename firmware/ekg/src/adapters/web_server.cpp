#include "web_server.h"

#include <esp_http_server.h>

#include <string>

#include "../core/wifi_form.h"
#include "setup_page.h"
#include "web_limits.h"

namespace ekg {
namespace {

constexpr size_t kMaxFormBytes = 1024;
constexpr size_t kTaskStackBytes = 8192;
constexpr uint16_t kSendTimeoutSeconds = 1;
constexpr uint16_t kMaxRoutes = 16;

// Browsers don't let other websites send this header, so they can't change settings.
constexpr char kRequiredHeader[] = "X-EKG";

struct Parts {
  Controller* controller;
  NetworkPort* network;
};

Parts parts = {};

esp_err_t sendHtml(httpd_req_t* request, const char* html) {
  httpd_resp_set_type(request, "text/html; charset=utf-8");
  return httpd_resp_sendstr(request, html);
}

esp_err_t sendJson(httpd_req_t* request, const std::string& json) {
  httpd_resp_set_type(request, "application/json");
  httpd_resp_set_hdr(request, "Cache-Control", "no-store");
  return httpd_resp_send(request, json.c_str(), json.size());
}

esp_err_t sendError(httpd_req_t* request, const char* status, const std::string& message) {
  httpd_resp_set_status(request, status);
  return sendJson(request, "{\"error\":" + jsonString(message) + "}");
}

esp_err_t sendResult(httpd_req_t* request, const Controller::Result& result) {
  return result.ok ? sendJson(request, "{}") : sendError(request, "500 Internal Server Error", result.message);
}

bool comesFromOurPage(httpd_req_t* request) { return httpd_req_get_hdr_value_len(request, kRequiredHeader) > 0; }

bool readBody(httpd_req_t* request, std::string& body) {
  if (request->content_len > kMaxFormBytes) return false;
  std::string buffer(request->content_len, '\0');
  size_t received = 0;
  while (received < buffer.size()) {
    const int count = httpd_req_recv(request, &buffer[received], buffer.size() - received);
    if (count <= 0) return false;
    received += count;
  }
  body = buffer;
  return true;
}

esp_err_t getIndex(httpd_req_t* request) {
  return sendHtml(request, "<!doctype html><meta name=viewport content='width=device-width'><title>EKG</title>"
                           "<p>simple-ekg is running</p><p><a href=/setup>Wi-Fi setup</a></p>");
}

esp_err_t getSetup(httpd_req_t* request) { return sendHtml(request, kSetupPage); }

esp_err_t getNetworks(httpd_req_t* request) {
  std::string json = "[";
  for (const NearbyWifi& wifi : parts.network->nearbyWifis()) {
    if (json.size() > 1) json += ",";
    json += "{\"name\":" + jsonString(wifi.name) + ",\"signal\":" + std::to_string(wifi.signal) +
            ",\"secured\":" + (wifi.secured ? "true" : "false") + "}";
  }
  return sendJson(request, json + "]");
}

esp_err_t getWifi(httpd_req_t* request) {
  const WifiCredentials saved = parts.network->savedWifi();
  return sendJson(request, "{\"name\":" + jsonString(saved.name) + ",\"address\":" + jsonString(saved.ip.address) +
                               ",\"router\":" + jsonString(saved.ip.router) + ",\"subnet\":" + jsonString(saved.ip.subnet) +
                               ",\"problem\":" + jsonString(parts.network->status().problem) + "}");
}

esp_err_t postWifi(httpd_req_t* request) {
  if (!comesFromOurPage(request)) return sendError(request, "403 Forbidden", "Please use the setup page.");
  std::string body;
  if (!readBody(request, body)) return sendError(request, "400 Bad Request", "The form could not be read. Please try again.");

  const WifiForm form = parseWifiForm(body, parts.network->savedWifi());
  if (!form.error.empty()) return sendError(request, "400 Bad Request", form.error);
  return sendResult(request, parts.controller->handle({EventType::SaveWifi, 0, form.credentials}));
}

esp_err_t deleteWifi(httpd_req_t* request) {
  if (!comesFromOurPage(request)) return sendError(request, "403 Forbidden", "Please use the setup page.");
  return sendResult(request, parts.controller->handle({EventType::ForgetWifi}));
}

}  // namespace

bool startWebServer(Controller& controller, NetworkPort& network, LiveStream& liveStream) {
  parts = {&controller, &network};

  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.stack_size = kTaskStackBytes;
  config.max_open_sockets = kMaxConnections;
  config.max_uri_handlers = kMaxRoutes;
  config.lru_purge_enable = true;  // browsers keep unused connections open
  config.send_wait_timeout = kSendTimeoutSeconds;
  // Notices phones that left without closing the connection.
  config.keep_alive_enable = true;
  config.keep_alive_idle = 5;
  config.keep_alive_interval = 5;
  config.keep_alive_count = 3;
  httpd_handle_t server = nullptr;
  if (httpd_start(&server, &config) != ESP_OK) return false;

  const struct {
    const char* uri;
    httpd_method_t method;
    esp_err_t (*handler)(httpd_req_t*);
  } routes[] = {
      {"/", HTTP_GET, getIndex},           {"/setup", HTTP_GET, getSetup},
      {"/api/networks", HTTP_GET, getNetworks}, {"/api/wifi", HTTP_GET, getWifi},
      {"/api/wifi", HTTP_POST, postWifi},  {"/api/wifi", HTTP_DELETE, deleteWifi},
  };
  for (const auto& route : routes) {
    httpd_uri_t uri = {};
    uri.uri = route.uri;
    uri.method = route.method;
    uri.handler = route.handler;
    if (httpd_register_uri_handler(server, &uri) != ESP_OK) return false;
  }
  return liveStream.start(server);
}

}  // namespace ekg
