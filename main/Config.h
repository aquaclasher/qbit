#pragma once
#include <Arduino.h>

// ============================================================================
// Hardware Target Configuration (Phase 2: ESP32-C3 SuperMini)
// ============================================================================
#if defined(ESP32)
  #define TARGET_ESP32_C3
  constexpr uint8_t  OLED_SDA_PIN      = 8;
  constexpr uint8_t  OLED_SCL_PIN      = 9;
  constexpr uint32_t I2C_CLOCK_HZ      = 400000UL; // Shared 400kHz HW I2C for SH1106 + MPU-6050
  constexpr uint8_t  PIN_TOUCH         = 3;        // Touch sensor / button on GPIO 3
  constexpr bool     TOUCH_ACTIVE_HIGH = true;     // true = TTP223 touch, false = INPUT_PULLUP button
  constexpr uint8_t  BATTERY_ADC_PIN   = 0;        // Optional 100k/100k divider on GPIO 0
  constexpr uint8_t  MPU6050_ADDR      = 0x68;
  constexpr uint32_t SERIAL_BAUD       = 115200UL;

  // Wireless WebApp & Dual OTA Settings
  constexpr const char* FIRMWARE_VERSION        = "3.5.3";
  constexpr uint8_t     CPU_FREQ_MHZ            = 80;              // 80MHz saves battery while keeping 33FPS smooth
  constexpr const char* MDNS_HOSTNAME           = "mochi";         // http://mochi.local
  constexpr const char* AP_SSID                 = "MochiBot-Setup";
  constexpr const char* AP_PASS                 = "mochibot";
  constexpr uint16_t    WIFI_CONNECT_TIMEOUT_MS = 11000;
  constexpr uint16_t    STREAM_UDP_PORT         = 4210;            // Fast 1-bit OLED frame UDP stream
#else
  // Fallback for AVR if ever compiled there
  constexpr uint32_t I2C_CLOCK_HZ      = 400000UL;
  constexpr uint32_t SERIAL_BAUD       = 9600UL;
#endif

// ============================================================================
// Display Configuration (1.3" 128x64 SH1106 I2C via U8g2)
// ============================================================================
constexpr uint8_t SCREEN_WIDTH      = 128;
constexpr uint8_t SCREEN_HEIGHT     = 64;
constexpr uint8_t OLED_I2C_ADDR     = 0x3C;    // Primary address (0x78 in 8-bit)

// ============================================================================
// Animation & Timing Constants
// ============================================================================
constexpr uint16_t FRAME_INTERVAL_MS     = 30;    // ~33 FPS liquid animation
constexpr uint16_t DEMO_CYCLE_MS         = 4000;  // 4s per expression in auto-demo
constexpr uint16_t BLINK_INTERVAL_MIN_MS = 2600;
constexpr uint16_t BLINK_INTERVAL_MAX_MS = 5600;
constexpr uint16_t BLINK_DURATION_MS     = 150;
constexpr uint16_t SACCADE_MIN_MS        = 900;
constexpr uint16_t SACCADE_MAX_MS        = 2400;
constexpr uint8_t  BANNER_BUF_SIZE       = 24;    // Fixed static buffer (zero heap)
