#pragma once

struct JoyDir;

int getJoystickX();
int getJoystickY();

int joyVertical();
int joyHorizontal();
JoyDir readJoystickDirection();