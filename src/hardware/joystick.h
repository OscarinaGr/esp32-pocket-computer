#pragma once


struct JoyDir {
  bool up, down, left, right;
};

int getJoystickX();
int getJoystickY();

int joyVertical();
int joyHorizontal();
JoyDir readJoystickDirection();