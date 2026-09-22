#pragma once

#include <SPI.h>

// OLED
constexpr int SCREEN_WIDTH = 128;
constexpr int SCREEN_HEIGHT = 64;
constexpr int OLED_RESET = -1;
constexpr int OLED_ADDR = 0x3C;

// I2C BUS
constexpr int SDA_PIN = 21;
constexpr int SCL_PIN = 22;

// RTC
constexpr bool RTC_ADJUST_ON_BOOT = true;


// SD Card
constexpr int SD_CS = 5;
constexpr int SD_SCK = 18;
constexpr int SD_MISO = 19;
constexpr int SD_MOSI = 23;

extern SPIClass sdSPI;