#pragma once

struct JoyDir {
  bool up, down, left, right;
};

void initJoystick();

int readJoystickYRaw();
int joystickYPosition(int minValue, int maxValue);

int getJoystickX();
int getJoystickY();

int joyVertical();
int joyHorizontal();
JoyDir readJoystickDirection();