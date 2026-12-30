#pragma once

#include <esp_http_server.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

#include "../core/sample_batch.h"

namespace ekg {

// Sends samples to every connected browser over WebSocket.
class LiveStream {
 public:
  bool start(httpd_handle_t server);

  // Never waits. If the queue is full, the batch is dropped and the browser sees a gap.
  void push(const SampleBatch& batch);

 private:
  static void run(void* self);
  void send(const SampleBatch& batch);

  httpd_handle_t server_ = nullptr;
  QueueHandle_t queue_ = nullptr;
};

}  // namespace ekg
