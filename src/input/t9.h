#pragma once

#include <Arduino.h>

void t9Process(char key, String &target, bool capsOn);

void drawT9Input(
    const String &title,
    const String &text,
    bool capsOn
);

void resetT9();