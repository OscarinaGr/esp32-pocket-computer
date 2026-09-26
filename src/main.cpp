
#include <Arduino.h>

#include "config.h"

#include "core/app_state.h"
#include "services/wifi.h"

#include "hardware/hardware.h"

#include "apps/home.h"
#include "apps/calendar.h"
#include "apps/notes.h"
#include "modules/files/file_browser.h"
#include "modules/files/file_viewer.h"
#include "apps/wifi.h"
#include "apps/calculator.h"
#include "apps/games/games.h"
#include "apps/system.h"
#include "apps/wiki/wiki_reader.h"
#include "apps/chat_whatsapp.h"

// ============================================================
// SETUP
// ============================================================

void setup() {

    Serial.begin(115200);

    // --------------------------------------------------------
    // Hardware
    // --------------------------------------------------------

    initHardware();
    initWiFi();

    // --------------------------------------------------------
    // SD filesystem
    // --------------------------------------------------------

    createDirectories();

    // --------------------------------------------------------
    // Initial app
    // --------------------------------------------------------

    currentApp = APP_HOME;

    Serial.println("System ready.");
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

        case APP_FILE_BROWSER:
            handleFileBrowser();
            break;

        case APP_WIFI:
            handleWiFi();
            break;

        case APP_CALCULATOR:
            handleCalculator();
            break;

        case APP_GAMES:
            handleGames();
            break;

        case APP_SYSTEM:
            handleSystem();
            break;

        case APP_DIAGNOSTICS:
            handleDiagnostics();
            break;

        case APP_WIKIREADER:
            handleWikiReader();
            break;
        
        case APP_CHAT_WHATSAPP:
            handleChatWhatsApp();
            break;

        default:
            currentApp = APP_HOME;
            break;
    }

    delay(5);
}