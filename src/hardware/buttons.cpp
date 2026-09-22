#include "buttons.h"
#include <Arduino.h>

// ============================================================
// BUTTONS (SELECT / BACK)
// ============================================================

constexpr int BUTTON_1 = 16;   // SELECT
constexpr int BUTTON_2 = 17;   // BACK

unsigned long lastButton1Time = 0;
unsigned long lastButton2Time = 0;

const unsigned long BUTTON_DEBOUNCE = 180;


bool buttonPressed(int pin) {

  unsigned long &lastTime =
    (pin == BUTTON_1) ? lastButton1Time : lastButton2Time;

  if (digitalRead(pin) == LOW) {

    if (millis() - lastTime > BUTTON_DEBOUNCE) {

      lastTime = millis();

      return true;
    }
  }

  return false;
}

void initButtons() {
  pinMode(BUTTON_1, INPUT_PULLUP);
  pinMode(BUTTON_2, INPUT_PULLUP);
}