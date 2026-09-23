#pragma once

#include <Adafruit_SSD1306.h>

extern Adafruit_SSD1306 display;

void initDisplay();
void drawHeader(const char* title);
void printCentered(String text, int y);
void showMessage(String line1, String line2, int delayMs = 1000);