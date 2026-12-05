#ifndef BH_CONFIG
#define BH_CONFIG

#include "Oled.hpp"
#include "Queue.hpp"
#include "Utils.hpp"
#include "esp_attr.h"
#include "esp_now.h"
#include <cstdint>
#include <iterator>

namespace bh {

class Config {
public:
  explicit Config(bh::MAC &macs, bh::AtomicState &state) noexcept
      pre(instance == nullptr) post(instance == this);
  ~Config() noexcept pre(instance == this);

  void loop() noexcept;

private:
  static Config *instance;

  static void ReceivedCallback(const ::esp_now_recv_info_t *esp_now_info,
                               const std::uint8_t *data, int data_len) noexcept;

  static void IRAM_ATTR ButtonPressed(void *args) noexcept {
    if (args != nullptr && bh::mode_button_debounce.accept()) {
      static_cast<bh::AtomicState *>(args)->store(bh::State::WorkingUSB,
                                                  std::memory_order_relaxed);
    }
  }

  static void IRAM_ATTR ResetConfig(void *args) noexcept {
    if (args != nullptr && bh::reset_button_debounce.accept()) {
      static_cast<std::atomic<std::uint32_t> *>(args)->store(
          1, std::memory_order_relaxed);
    }
  }

  bh::Queue<std::array<std::uint8_t, 6>, 3> m_queue{};
  bh::MAC &m_peers;
  bh::AtomicState &state;
  bh::Oled m_oled{};
  std::atomic<std::uint32_t> m_reset{0};
};

} // namespace bh

#endif
