#pragma once

#include <Arduino.h>

enum T9Action {
  T9_NONE,
  T9_CHANGED,
  T9_CONFIRM,
  T9_CANCEL
};

extern String textBuffer;

void t9Process(char key, String &target, bool capsOn);

void drawT9Input(
    const String &title,
    const String &text,
    bool capsOn
);

void handleT9HorizontalScroll(String &target);

T9Action handleT9Input(
  String &target,
  bool &capsOn
);

void resetT9();