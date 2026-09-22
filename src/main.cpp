#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <Keypad.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <SPI.h>
#include <SD.h>

#include "core/app_state.h"
#include "hardware/hardware.h"
#include "config.h"


// ============================================================
// GENERAL UI
// ============================================================

unsigned long lastScreenUpdate = 0;


// ============================================================
// SETUP
// ============================================================

void setup() {

  Serial.begin(115200);

  delay(500);

  Serial.println();
  Serial.println("==============================");
  Serial.println(" ESP32 POCKET COMPUTER");
  Serial.println(" Prototype v2");
  Serial.println("==============================");

  initHardware();


  // ----------------------------------------------------------
  // BUTTONS
  // ----------------------------------------------------------

  pinMode(BUTTON_1, INPUT_PULLUP);
  pinMode(BUTTON_2, INPUT_PULLUP);


  // ----------------------------------------------------------
  // JOYSTICK
  // ----------------------------------------------------------

  analogReadResolution(12);


  // ----------------------------------------------------------
  // I2C
  // ----------------------------------------------------------

  







  // ----------------------------------------------------------
  // WIFI
  // ----------------------------------------------------------

  WiFi.mode(WIFI_STA);

  WiFi.disconnect(true);

  delay(100);


  // ----------------------------------------------------------
  // DONE
  // ----------------------------------------------------------

  currentApp = APP_HOME;

  menuIndex = 0;
  homePageIndex = 0;

  display.clearDisplay();
  display.display();
}


// ============================================================
// LOOP
// ============================================================

void loop() {

  switch (currentApp) {

    case APP_HOME:
      handleHome();
      break;

    case APP_CALENDAR:
      handleCalendar();
      break;

    case APP_NOTES:
      handleNotes();
      break;

    case APP_FILES:
      handleFiles();
      break;

    case APP_FILE_VIEWER:
      handleFileViewer();
      break;

    case APP_WIFI:
      handleWiFi();
      break;

    case APP_SYSTEM:
      handleSystem();
      break;

    case APP_DIAGNOSTICS:
      handleDiagnostics();
      break;

    case APP_CALCULATOR:
      handleCalculator();
      break;

    case APP_SNAKE:
      handleSnake();
      break;

    case APP_PONG:
      handlePong();
      break;

    case APP_FLAPPY:
      handleFlappy();
      break;

    case APP_WIKIREADER:
      handleWikiReader();
      break;

    case APP_CLOCK_SETTINGS:
      handleClockSettings();
      break;
  }

  delay(5);
}
