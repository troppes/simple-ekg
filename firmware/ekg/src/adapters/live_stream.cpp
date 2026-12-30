#include "live_stream.h"

#include <esp_random.h>
#include <freertos/task.h>
#include <lwip/sockets.h>

#include <string>

#include "web_limits.h"

namespace ekg {
namespace {

constexpr size_t kQueuedBatches = 50;  // 2 seconds
constexpr size_t kTaskStackBytes = 4096;
constexpr UBaseType_t kTaskPriority = 3;
constexpr BaseType_t kTaskCore = 0;  // sampling runs on core 1
constexpr size_t kMaxIncomingBytes = 64;

// Browsers let any website open a WebSocket, but not read our pages. So a connection only gets
// samples after it has sent the token, which other websites can't know.
std::string token;

// Marks connections that sent the token.
char accepted;
void keepMarker(void*) {}

std::string createToken() {
  char text[33];
  snprintf(text, sizeof(text), "%08lx%08lx%08lx%08lx", static_cast<unsigned long>(esp_random()),
           static_cast<unsigned long>(esp_random()), static_cast<unsigned long>(esp_random()),
           static_cast<unsigned long>(esp_random()));
  return text;
}

esp_err_t sendToken(httpd_req_t* request) {
  httpd_resp_set_type(request, "text/plain");
  httpd_resp_set_hdr(request, "Cache-Control", "no-store");
  return httpd_resp_send(request, token.c_str(), token.size());
}

// The server only calls this for messages, not when the connection opens.
esp_err_t receiveMessage(httpd_req_t* request) {
  uint8_t text[kMaxIncomingBytes];
  httpd_ws_frame_t frame = {};
  frame.payload = text;
  const esp_err_t result = httpd_ws_recv_frame(request, &frame, sizeof(text));
  if (result != ESP_OK) return result;
  if (frame.type != HTTPD_WS_TYPE_TEXT || token != std::string(reinterpret_cast<char*>(text), frame.len)) return ESP_FAIL;

  const int enabled = 1;
  setsockopt(httpd_req_to_sockfd(request), IPPROTO_TCP, TCP_NODELAY, &enabled, sizeof(enabled));
  request->sess_ctx = &accepted;
  request->free_ctx = keepMarker;
  return ESP_OK;
}

bool canSendWithoutWaiting(int socket) {
  fd_set sockets;
  FD_ZERO(&sockets);
  FD_SET(socket, &sockets);
  timeval noWait = {};
  return select(socket + 1, nullptr, &sockets, nullptr, &noWait) == 1;
}

}  // namespace

bool LiveStream::start(httpd_handle_t server) {
  server_ = server;
  queue_ = xQueueCreate(kQueuedBatches, sizeof(SampleBatch));
  if (queue_ == nullptr) return false;
  token = createToken();

  httpd_uri_t tokenUri = {};
  tokenUri.uri = "/api/live-token";
  tokenUri.method = HTTP_GET;
  tokenUri.handler = sendToken;
  if (httpd_register_uri_handler(server, &tokenUri) != ESP_OK) return false;

  httpd_uri_t uri = {};
  uri.uri = "/live";
  uri.method = HTTP_GET;
  uri.handler = receiveMessage;
  uri.is_websocket = true;
  if (httpd_register_uri_handler(server, &uri) != ESP_OK) return false;
  return xTaskCreatePinnedToCore(run, "live", kTaskStackBytes, this, kTaskPriority, nullptr, kTaskCore) == pdPASS;
}

void LiveStream::push(const SampleBatch& batch) {
  if (queue_ != nullptr) xQueueSend(queue_, &batch, 0);
}

void LiveStream::run(void* self) {
  auto* stream = static_cast<LiveStream*>(self);
  SampleBatch batch;
  while (true) {
    if (xQueueReceive(stream->queue_, &batch, portMAX_DELAY) == pdTRUE) stream->send(batch);
  }
}

void LiveStream::send(const SampleBatch& batch) {
  uint8_t message[kMessageBytes];
  encodeMessage(batch, message);
  httpd_ws_frame_t frame = {};
  frame.type = HTTPD_WS_TYPE_BINARY;
  frame.payload = message;
  frame.len = sizeof(message);

  int clients[kMaxConnections];
  size_t count = kMaxConnections;
  if (httpd_get_client_list(server_, &count, clients) != ESP_OK) return;
  for (size_t i = 0; i < count; ++i) {
    if (httpd_ws_get_fd_info(server_, clients[i]) != HTTPD_WS_CLIENT_WEBSOCKET) continue;
    if (httpd_sess_get_ctx(server_, clients[i]) != &accepted) continue;
    // A slow browser misses this batch and sees a gap, so it can't hold up the others.
    if (!canSendWithoutWaiting(clients[i])) continue;
    if (httpd_ws_send_frame_async(server_, clients[i], &frame) != ESP_OK) httpd_sess_trigger_close(server_, clients[i]);
  }
}

}  // namespace ekg
