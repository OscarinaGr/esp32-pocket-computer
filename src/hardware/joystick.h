#pragma once

constexpr unsigned long JOY_X_REPEAT_MS = 550;
constexpr unsigned long JOY_Y_REPEAT_MS = 180;

struct JoyDir {
  bool up, down, left, right;
};

void initJoystick();

int readJoystickYRaw();
int joystickYPosition(int minValue, int maxValue);

int getJoystickX();
int getJoystickY();

int joyVertical(unsigned long repeatMs = JOY_Y_REPEAT_MS);
int joyHorizontal(unsigned long repeatMs = JOY_X_REPEAT_MS);
JoyDir readJoystickDirection();