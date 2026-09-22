#include "joystick.h"
#include <Arduino.h>

// ============================================================
// JOYSTICK
// ============================================================

#define JOY_X_PIN 34
#define JOY_Y_PIN 35

#define JOY_CENTER 2048
#define JOY_INVERT_Y true
#define JOY_INVERT_X true

// Vertical = scrolling. Kept sensitive/fast for easy navigation.
#define JOY_Y_DEADZONE   500
#define JOY_Y_REPEAT_MS  180

// Horizontal = paging. Deliberately less sensitive: bigger
// deadzone + longer cooldown, so pages don't change by accident.
#define JOY_X_DEADZONE   1000
#define JOY_X_REPEAT_MS  550
const int T9_SCROLL_STEP = 8;

const unsigned long T9_SCROLL_REPEAT_MS = 100;
unsigned long lastT9ScrollTime = 0;

// Used for real-time game movement (Snake), no repeat cooldown,
// just a deadzone.
#define JOY_GAME_DEADZONE 700

unsigned long lastJoyYTime = 0;
unsigned long lastJoyXTime = 0;


int readJoystickYRaw() {
    int raw = analogRead(JOY_Y_PIN);

    if (JOY_INVERT_Y)
        raw = 4095 - raw;

    return raw;
}

int joystickYPosition(int minValue, int maxValue) {
    int raw = readJoystickYRaw();
    return map(raw, 0, 4095, minValue, maxValue);
}


// Discrete, debounced vertical read for scrolling menus/lists.
// Returns -1 (up), 1 (down), or 0. Fast repeat, small deadzone
// -> easy, responsive scrolling.
int joyVertical() {

  int raw = analogRead(JOY_Y_PIN);
  int delta = raw - JOY_CENTER;

  if (JOY_INVERT_Y) delta = -delta;

  if (abs(delta) < JOY_Y_DEADZONE) return 0;

  if (millis() - lastJoyYTime < JOY_Y_REPEAT_MS) return 0;

  lastJoyYTime = millis();

  return (delta < 0) ? -1 : 1;
}


// Discrete, debounced horizontal read for changing pages.
// Returns -1 (left), 1 (right), or 0. Bigger deadzone + longer
// cooldown than joyVertical() on purpose -> "less sensitive",
// so it takes a deliberate push to flip a page.
int joyHorizontal() {

  int raw = analogRead(JOY_X_PIN);
  int delta = raw - JOY_CENTER;

  if (JOY_INVERT_X) delta = -delta;  

  if (abs(delta) < JOY_X_DEADZONE) return 0;

  if (millis() - lastJoyXTime < JOY_X_REPEAT_MS) return 0;

  lastJoyXTime = millis();

  return (delta < 0) ? -1 : 1;
}


// Raw 4-direction read for real-time game movement (Snake).
// No repeat cooldown here -- the caller's own move timer
// handles pacing. Y is inverted the same way as everywhere else.
JoyDir readJoystickDirection() {

  JoyDir d = { false, false, false, false };

  int rx = analogRead(JOY_X_PIN) - JOY_CENTER;
  int ry = analogRead(JOY_Y_PIN) - JOY_CENTER;

  if (JOY_INVERT_Y) ry = -ry;
  if (JOY_INVERT_X) rx = -rx;

  if (abs(rx) > abs(ry)) {

    if (rx > JOY_GAME_DEADZONE) d.right = true;
    else if (rx < -JOY_GAME_DEADZONE) d.left = true;

  } else {

    if (ry > JOY_GAME_DEADZONE) d.down = true;
    else if (ry < -JOY_GAME_DEADZONE) d.up = true;
  }

  return d;
}

int getJoystickX() {
    return analogRead(JOY_X_PIN);
}

int getJoystickY() {
    return analogRead(JOY_Y_PIN);
}

void initJoystick() {
  analogReadResolution(12);
}