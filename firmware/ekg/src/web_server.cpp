#include "web_server.h"

#include <esp_http_server.h>

namespace ekg {
namespace {

esp_err_t sendIndex(httpd_req_t* request) {
  httpd_resp_set_type(request, "text/plain");
  return httpd_resp_sendstr(request, "simple-ekg is running\n");
}

}  // namespace

bool startWebServer() {
  httpd_handle_t server = nullptr;
  const httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  if (httpd_start(&server, &config) != ESP_OK) return false;

  httpd_uri_t index = {};
  index.uri = "/";
  index.method = HTTP_GET;
  index.handler = sendIndex;
  return httpd_register_uri_handler(server, &index) == ESP_OK;
}

}  // namespace ekg
