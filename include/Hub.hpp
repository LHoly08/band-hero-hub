#ifndef BH_HUB
#define BH_HUB

#include "Queue.hpp"
#include "Utils.hpp"
#include "esp_attr.h"
#include "esp_now.h"
#include "freertos/FreeRTOS.h"
#include <array>
#include <cstdint>
#include <cstring>

namespace bh {

class Hub {
public:
  explicit Hub(const bh::MAC &peers, bh::AtomicState &state) noexcept
      pre(instance == nullptr) post(instance == this);
  ~Hub() noexcept pre(instance == this);
  void loop() noexcept;

private:
  static Hub *instance;

  static void ReceivedCallback(const ::esp_now_recv_info_t *esp_now_info,
                               const std::uint8_t *data, int data_len) noexcept;

  static void IRAM_ATTR ButtonPressed(void *args) noexcept {
    if (args != nullptr && bh::mode_button_debounce.accept()) {
      static_cast<bh::AtomicState *>(args)->store(bh::State::Configuring,
                                                  std::memory_order_relaxed);
    }
  }

  bh::Queue<std::uint32_t, 40> m_queue;
  const bh::MAC &m_peers;

  bh::AtomicState &state;
};

} // namespace bh

#endif
