#pragma once

// Bench setup. TFT BL goes to 3V3, not a GPIO. Keep USB and boot pins free.
constexpr int TFT_SCLK_PIN = 4;
constexpr int TFT_MOSI_PIN = 6;
constexpr int TFT_RST_PIN = 5;
constexpr int TFT_DC_PIN = 7;
constexpr int TFT_CS_PIN = 10;
constexpr int IMU_SDA = 0;
constexpr int IMU_SCL = 1;
// I2S RX: USB CDC only. Do not use UART0 or PWM backlight on these pins.
constexpr int MIC_SCK = 3;
constexpr int MIC_WS = 21;
constexpr int MIC_SD = 20;
constexpr int LCD_ROTATION = 0; // Direct view, no prism
