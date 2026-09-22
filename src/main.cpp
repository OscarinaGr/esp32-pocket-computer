#include <Arduino.h>

#include "config.h"
#include "core/app_state.h"
#include "hardware/hardware.h"

#include "services/wifi.h"

// App headers
#include "apps/home.h"
#include "apps/calendar.h"
#include "apps/notes.h"
#include "apps/wifi.h"
#include "apps/system.h"
#include "apps/calculator.h"
#include "apps/games/games.h"
#include "apps/wiki_reader.h"
#include "apps/clock.h"

#include "modules/file_browser.h"
#include "modules/file_viewer.h"

void setup() {

  Serial.begin(115200);
  delay(500);

  Serial.println();
  Serial.println("==============================");
  Serial.println(" ESP32 POCKET COMPUTER");
  Serial.println(" Prototype v2");
  Serial.println("==============================");

  initHardware();
  initWiFi();

  currentApp = APP_HOME;

  display.clearDisplay();
  display.display();
}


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
      handleFileBrowser();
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