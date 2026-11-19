#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ranges>
#include <vector>

#include "Config.hpp"
#include "Hub.hpp"
#include "esp_event.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "nvs_flash.h"

#include "freertos/FreeRTOS.h"
#include "freertos/projdefs.h"
#include "freertos/task.h"

extern "C" void app_main() {

  ESP_ERROR_CHECK(::nvs_flash_init());
  ESP_ERROR_CHECK(::esp_netif_init());
  ESP_ERROR_CHECK(::esp_event_loop_create_default());

  bh::AtomicState state{bh::State::WorkingUSB};

  bh::MAC instrumentMacs{};

  vTaskDelay(pdMS_TO_TICKS(1000));

infinite_loop: {
  switch (state.load(std::memory_order_relaxed)) {

  case bh::State::Configuring: {

    bh::Config hub(instrumentMacs, state);
    hub.loop();
  } break;

  case bh::State::WorkingUSB: {

    bh::Hub hub(instrumentMacs, state);
    hub.loop();
  } break;
  }
}
  goto infinite_loop;
}
