#include <cstdio>

#include "Hub.hpp"

#include "esp_intr_alloc.h"
#include "esp_now.h"
#include "esp_wifi.h"
#include "nvs_flash.h"

#include "driver/gpio.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace bh {

bh::Hub::Hub(const bh::MAC &peers, bh::AtomicState &state) noexcept
    : m_peers(peers), state(state) {
  ESP_ERROR_CHECK(::gpio_install_isr_service(ESP_INTR_FLAG_IRAM));
  {
    ::wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(::esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(::esp_wifi_set_mode(::WIFI_MODE_STA));
    ESP_ERROR_CHECK(::esp_wifi_start());

    ESP_ERROR_CHECK(::esp_now_init());
  }
  {
    ::gpio_config_t cfg;

    cfg.pin_bit_mask = 1ULL << bh::PIN;
    cfg.mode = ::GPIO_MODE_INPUT;
    cfg.pull_up_en = ::GPIO_PULLUP_DISABLE;
    cfg.pull_down_en = ::GPIO_PULLDOWN_ENABLE;
    cfg.intr_type = ::GPIO_INTR_POSEDGE;

    ESP_ERROR_CHECK(::gpio_config(&cfg));
  }

  instance = this;

  ESP_ERROR_CHECK(::gpio_isr_handler_add(bh::PIN, ButtonPressed, &state));
  ESP_ERROR_CHECK(::esp_now_register_recv_cb(ReceivedCallback));
}

bh::Hub::~Hub() noexcept {
  (void)::esp_now_unregister_recv_cb();
  (void)::esp_now_deinit();

  (void)::esp_wifi_stop();
  (void)::esp_wifi_deinit();

  ::gpio_isr_handler_remove(bh::PIN);
  ::gpio_uninstall_isr_service();

  instance = nullptr;
}

void bh::Hub::loop() noexcept {

  while (state.load(std::memory_order_relaxed) == bh::State::WorkingUSB) {

    if (std::uint32_t val{}; m_queue.pop(&val)) [[likely]] {

      (void)std::fwrite(&val, 1, sizeof(val), stdout);
      (void)std::fflush(stdout);
    }
  }
}

bh::Hub *bh::Hub::instance = nullptr;

void bh::Hub::ReceivedCallback(const ::esp_now_recv_info_t *esp_now_info,
                               const std::uint8_t *data,
                               int data_len) noexcept {

  if (instance == nullptr || esp_now_info == nullptr ||
      esp_now_info->src_addr == nullptr || data == nullptr ||
      data_len != sizeof(std::uint32_t)) {
    return;
  }

  std::uint32_t val{};
  std::memcpy(&val, data, data_len);

  std::array<std::uint8_t, 6> macAddress{};
  std::memcpy(macAddress.data(), esp_now_info->src_addr, macAddress.size());

  const auto &m_peers = instance->m_peers;

  for (std::uint8_t i{}; i < m_peers.size(); ++i) {

    if (macAddress == m_peers[i]) {
      val |= i;
      (void)instance->m_queue.push(val);
      return;
    }
  }
}

} // namespace bh
