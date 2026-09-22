#include <Wire.h>
#include "../config.h"
#include "display.h"

// ============================================================
// DISPLAY
// ============================================================

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);

void initDisplay() {
  if (!display.begin(
        SSD1306_SWITCHCAPVCC,
        OLED_ADDR
      )) {

    Serial.println("OLED FAILED");

    while (true) {
      delay(1000);
    }
  }


  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  printCentered(
    "ESP32 POCKET COMPUTER",
    22
  );

  printCentered(
    "Starting...",
    36
  );

  display.display();

  delay(1000);

}



// ============================================================
// HEADER
// ============================================================

void drawHeader(
  const char* title
) {

  display.setTextSize(1);

  display.setCursor(
    0,
    0
  );

  display.print(
    title
  );

  display.drawLine(
    0,
    9,
    127,
    9,
    SSD1306_WHITE
  );
}


// ============================================================
// CENTERED TEXT
// ============================================================

void printCentered(
  String text,
  int y
) {

  int16_t x1;
  int16_t y1;

  uint16_t w;
  uint16_t h;

  display.getTextBounds(
    text,
    0,
    y,
    &x1,
    &y1,
    &w,
    &h
  );

  int x =
    (128 - w) / 2;

  display.setCursor(
    x,
    y
  );

  display.print(
    text
  );
}


// ============================================================
// MESSAGE
// ============================================================

void showMessage(
  String line1,
  String line2,
  int delayMs
) {

  display.clearDisplay();

  display.setTextSize(1);

  printCentered(
    line1,
    22
  );

  printCentered(
    line2,
    36
  );

  display.display();

  delay(delayMs);
}