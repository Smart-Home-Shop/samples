// Minimal WS2812 driver for the RMT peripheral of the ESP32-S3 and ESP32-C3.
// It uses the whole RMT transmit memory and a high-priority interrupt, so that USB or Wi-Fi activity
// cannot open a gap mid-frame (which the LEDs would latch as a reset, showing garbage further down
// the chain).
#pragma once
#include <Arduino.h>
#include <driver/rmt.h>

class Ws2812 {
 public:
  Ws2812(uint8_t pin, uint16_t count) : pin_((gpio_num_t)pin), count_(count) {}

  bool begin() {
    items_ = (rmt_item32_t *)heap_caps_malloc(sizeof(rmt_item32_t) * count_ * 24, MALLOC_CAP_INTERNAL);
    if (!items_) return false;
    rmt_config_t cfg = RMT_DEFAULT_CONFIG_TX(pin_, CHANNEL);
    cfg.clk_div = 2;                  // 80 MHz / 2 = 25 ns per tick
    cfg.mem_block_num = 4;            // all of the TX memory
    cfg.tx_config.idle_output_en = true;
    cfg.tx_config.idle_level = RMT_IDLE_LEVEL_LOW;
    if (rmt_config(&cfg) != ESP_OK) return false;
    if (rmt_driver_install(CHANNEL, 0, ESP_INTR_FLAG_LEVEL3) != ESP_OK) return false;
    gpio_set_drive_capability(pin_, GPIO_DRIVE_CAP_3);  // sharper edges into the 5 V LED input
    return true;
  }

  // Sends one frame. grb holds 3 bytes per LED in wire order: green, red, blue.
  void write(const uint8_t *grb) {
    const rmt_item32_t zero = {{{12, 1, 36, 0}}};  // 300 ns high, 900 ns low
    const rmt_item32_t one = {{{30, 1, 24, 0}}};   // 750 ns high, 600 ns low
    rmt_item32_t *item = items_;
    for (int i = 0; i < count_ * 3; i++)
      for (int bit = 7; bit >= 0; bit--) *item++ = (grb[i] >> bit) & 1 ? one : zero;
    rmt_write_items(CHANNEL, items_, count_ * 24, true);
    delayMicroseconds(300);                        // the LEDs latch after 280 us of silence
  }

 private:
  static constexpr rmt_channel_t CHANNEL = RMT_CHANNEL_0;
  gpio_num_t pin_;
  uint16_t count_;
  rmt_item32_t *items_ = nullptr;
};
