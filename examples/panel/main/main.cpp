#include <esp_event.h>
#include <esp_log.h>
#include <esp_netif.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <nvs_flash.h>

#include "protocol_examples_common.h"
#include "webpanel.hpp"

static const char *TAG = "idf-webpanel";

// Everything the dashboard shows, read by the cards below
struct Readings {
  float temperature;
  float humidity;
  float voltage;
  float current;
  bool running;
};

panel::Board<Readings> s_panel{
    "Sample Board",
    {
        {"T 1 Temperature", "°C", 1, [](const Readings &r) { return r.temperature; }},
        {"H 1 Humidity", "%", 1, [](const Readings &r) { return r.humidity; }},
        {"V 1 Voltage", "V", 1, [](const Readings &r) { return r.voltage; }},
        {"I 1 Current", "A", 1, [](const Readings &r) { return r.current; }},
        {"State", [](const Readings &r) { return r.running ? "Running" : "Stopped"; }},
    },
};

static void metrics_task(void *arg) {
  uint32_t tick = 0;
  while (true) {
    tick++;

    const float dummy = static_cast<float>(tick % 100);
    s_panel.update([&](Readings &r) {
      r.temperature = dummy;
      r.humidity = dummy;
      r.voltage = dummy;
      r.current = dummy;
    });

    // Another task could own this field: update changes only what it sets
    if (tick % 10 == 0) {
      s_panel.update([&](Readings &r) { r.running = !r.running; });
    }

    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

extern "C" void app_main(void) {
  ESP_ERROR_CHECK(nvs_flash_init());
  ESP_ERROR_CHECK(esp_netif_init());
  ESP_ERROR_CHECK(esp_event_loop_create_default());

  xTaskCreate(metrics_task, "metrics", 3072, nullptr, 5, nullptr);

  if (example_connect() != ESP_OK) {
    ESP_LOGE(TAG,
             "Wi-Fi not connected; HTTP server will not be reachable on LAN");
    return;
  }

  panel::init("sample", s_panel);
}
