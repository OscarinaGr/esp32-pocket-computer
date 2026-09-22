#pragma once

#include <Arduino.h>

enum AppState {

  APP_HOME,

  APP_CALENDAR,
  APP_NOTES,
  APP_FILES,
  APP_FILE_VIEWER,

  APP_WIFI,
  APP_SYSTEM,
  APP_DIAGNOSTICS,

  APP_CALCULATOR,
  APP_SNAKE,
  APP_PONG,
  APP_FLAPPY,

  APP_WIKIREADER,

  APP_CLOCK_SETTINGS

};

extern AppState currentApp;
extern String openedFile;