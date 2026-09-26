// #include <Arduino.h>

#include "config.h"
#include "core/app_state.h"
#include "hardware/hardware.h"

#include "esp_bt.h"

// #include "services/wifi.h"

// // App headers
#include "apps/home.h"
// #include "apps/calendar.h"
// #include "apps/notes.h"
// #include "apps/wifi.h"
// #include "apps/system.h"
// #include "apps/calculator.h"
// #include "apps/games/games.h"
// #include "apps/wiki/wiki_reader.h"
#include "apps/mp3_player.h"
// #include "apps/clock.h"

// #include "modules/files/file_browser.h"
// #include "modules/files/file_viewer.h"

#include "esp_heap_caps.h"

void printHeap(const char* label) {

    Serial.println();
    Serial.print("[HEAP] ");
    Serial.println(label);

    Serial.printf(
        "  free heap       = %u\n",
        ESP.getFreeHeap()
    );

    Serial.printf(
        "  min free heap   = %u\n",
        ESP.getMinFreeHeap()
    );

    Serial.printf(
        "  max alloc heap  = %u\n",
        ESP.getMaxAllocHeap()
    );

    Serial.printf(
        "  internal 8-bit  = %u\n",
        heap_caps_get_free_size(
            MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT
        )
    );

    Serial.printf(
        "  internal largest = %u\n",
        heap_caps_get_largest_free_block(
            MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT
        )
    );
}
void setup() {

    Serial.begin(115200);
    delay(500);

    printHeap("main.cpp startup");

    

    initHardware();

    printHeap("after initHardware");

    esp_err_t err =
        esp_bt_controller_mem_release(ESP_BT_MODE_BLE);

    Serial.printf(
        "BLE mem release: %s\n",
        esp_err_to_name(err)
    );

    printHeap("after BLE release");

    // initWiFi();

    currentApp = APP_HOME;

    display.clearDisplay();
    display.display();

    printHeap("end of setup");
}


void loop() {

  switch (currentApp) {

    case APP_HOME:
      handleHome();
      break;

//     case APP_CALENDAR:
//       handleCalendar();
//       break;

//     case APP_NOTES:
//       handleNotes();
//       break;

//     case APP_FILE_BROWSER:
//       handleFileBrowser();
//       break;

//     case APP_FILE_VIEWER:
//       handleFileViewer();
//       break;

//     case APP_WIFI:
//       handleWiFi();
//       break;

//     case APP_SYSTEM:
//       handleSystem();
//       break;

//     case APP_DIAGNOSTICS:
//       handleDiagnostics();
//       break;

//     case APP_CALCULATOR:
//       handleCalculator();
//       break;

//     case APP_GAMES:
//       handleGames();
//       break;

//     case APP_WIKIREADER:
//       handleWikiReader();
//       break;

    case APP_MP3PLAYER:
      handleMP3Player();
      break;

//     case APP_CLOCK_SETTINGS:
//       handleClockSettings();
//       break;
  }

  delay(5);
}
