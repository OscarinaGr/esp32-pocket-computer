#pragma once

#include <Arduino.h>

enum AppState {

  APP_HOME,

  APP_CALENDAR,
  APP_NOTES,
  APP_FILE_BROWSER,
  APP_FILE_VIEWER,

  APP_WIFI,
  APP_SYSTEM,
  APP_DIAGNOSTICS,

  APP_CALCULATOR,
  APP_GAMES,

  APP_WIKIREADER,
  APP_MP3PLAYER,
  APP_CHAT_WHATSAPP,

  APP_CLOCK_SETTINGS

};

extern AppState currentApp;
extern String openedFile;