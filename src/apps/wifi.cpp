#include "wifi.h"

#include <WIFi.h>

#include "../core/navigation.h"

#include "../input/t9.h"

#include "../hardware/display.h"
#include "../hardware/joystick.h"
#include "../hardware/keypad.h"

// ============================================================
// WIFI
// ============================================================

// ============================================================
// WIFI STATE
// ============================================================

int wifiIndex = 0;
int wifiCount = 0;
bool wifiScanned = false;

bool wifiEnteringPassword = false;
bool wifiCapsOn = false;

String wifiPassword = "";
String wifiTargetSSID = "";

bool wifiChoosingPassword = false;
int wifiPasswordIndex = 0;

// ============================================================
// WIFI PASSWORD PRESETS
// ============================================================

const char* wifiPresetPasswords[] = {

  "RedmiNEWPHONE2025",
  "RuangBelajar"

};

const int WIFI_PRESET_COUNT =
  sizeof(wifiPresetPasswords) /
  sizeof(wifiPresetPasswords[0]);

void connectToSelectedWiFi() {

  display.clearDisplay();

  drawHeader("WIFI");

  display.setCursor(0, 22);
  display.print("Connecting to:");

  display.setCursor(0, 34);

  String displaySSID = wifiTargetSSID;

  if (displaySSID.length() > 20)
    displaySSID =
      displaySSID.substring(0, 20);

  display.print(displaySSID);

  display.display();


  WiFi.begin(
    wifiTargetSSID.c_str(),
    wifiPassword.c_str()
  );


  unsigned long start = millis();

  while (
    WiFi.status() != WL_CONNECTED &&
    millis() - start < 8000
  ) {

    delay(200);
  }


  if (WiFi.status() == WL_CONNECTED) {

    showMessage(
      "CONNECTED",
      wifiTargetSSID,
      1000
    );

  } else {

    showMessage(
      "CONNECT FAILED",
      "Check password",
      1000
    );
  }

  wifiPassword = "";
}



void handleWiFi() {

  // ==========================================================
  // PASSWORD METHOD SELECTION
  // ==========================================================

  if (wifiChoosingPassword) {

    display.clearDisplay();

    drawHeader("PASSWORD");

    display.setCursor(0, 17);
    display.print("Network:");

    String ssid = wifiTargetSSID;

    if (ssid.length() > 20)
      ssid = ssid.substring(0, 20);

    display.setCursor(0, 27);
    display.print(ssid);

    // --------------------------------------------------------
    // OPTIONS
    // --------------------------------------------------------

    for (int i = 0; i <= WIFI_PRESET_COUNT; i++) {

      int y = 37 + i * 7;

      if (wifiPasswordIndex == i) {

        display.fillRect(
          0,
          y - 1,
          128,
          8,
          SSD1306_WHITE
        );

        display.setTextColor(SSD1306_BLACK);
      }

      display.setCursor(0, y);

      display.print("> ");

      if (i == 0) {

        display.print("Enter password");

      } else {

        display.print("Preset ");
        display.print(i);
      }

      display.setTextColor(SSD1306_WHITE);
    }

    display.display();

    // --------------------------------------------------------
    // NAVIGATION
    // --------------------------------------------------------

    int vy = joyVertical();

    if (vy < 0) {

      wifiPasswordIndex--;

      if (wifiPasswordIndex < 0)
        wifiPasswordIndex = WIFI_PRESET_COUNT;
    }

    if (vy > 0) {

      wifiPasswordIndex++;

      if (wifiPasswordIndex > WIFI_PRESET_COUNT)
        wifiPasswordIndex = 0;
    }

    char key = getKey();

    // --------------------------------------------------------
    // SELECT
    // --------------------------------------------------------

    if (key == 'D') {

      // Manual password
      if (wifiPasswordIndex == 0) {

        wifiPassword = "";
        wifiCapsOn = false;

        wifiChoosingPassword = false;
        wifiEnteringPassword = true;

        return;
      }

      // Preset password
      wifiPassword =
        wifiPresetPasswords[wifiPasswordIndex - 1];

      wifiChoosingPassword = false;

      connectToSelectedWiFi();

      return;
    }

    // --------------------------------------------------------
    // BACK
    // --------------------------------------------------------

    if (key == '*') {

      wifiChoosingPassword = false;

      return;
    }

    return;
  }
    // ----------------------------------------------------------
    // PASSWORD ENTRY
    // ----------------------------------------------------------

    if (wifiEnteringPassword) {

      drawT9Input(
        wifiTargetSSID,
        wifiPassword,
        wifiCapsOn
      );

      char key = keypad.getKey();

      if (!key) {
        if (buttonPressed(BUTTON_1)) key = 'D';
        else if (buttonPressed(BUTTON_2)) key = '*';
      }


      // --------------------------------------------------------
      // CANCEL
      // --------------------------------------------------------

      if (key == '*') {

        wifiEnteringPassword = false;
        wifiPassword = "";

        return;
      }


      // --------------------------------------------------------
      // CAPS
      // --------------------------------------------------------

      if (key == '#') {

        wifiCapsOn = !wifiCapsOn;

        return;
      }


      // --------------------------------------------------------
      // BACKSPACE
      // --------------------------------------------------------

      if (key == 'C') {

        if (wifiPassword.length() > 0) {

          wifiPassword.remove(
            wifiPassword.length() - 1
          );
        }

        return;
      }


      // --------------------------------------------------------
      // T9 INPUT
      // --------------------------------------------------------

      if (
        key >= '0' &&
        key <= '9'
      ) {

        t9Process(
          key,
          wifiPassword,
          wifiCapsOn
        );

        return;
      }


      // --------------------------------------------------------
      // CONNECT
      // --------------------------------------------------------

      if (key == 'D') {

        connectToSelectedWiFi();


        wifiEnteringPassword = false;

        // Keep the existing scan results.
        // We do NOT automatically rescan here.
        return;
      }

      return;
    }


    // ==========================================================
    // WIFI LIST
    // ==========================================================

    // ----------------------------------------------------------
    // FIRST ENTRY -> SCAN ONCE
    // ----------------------------------------------------------

    if (!wifiScanned) {

      display.clearDisplay();

      drawHeader("WIFI");

      display.setCursor(
        0,
        20
      );

      display.print(
        "Scanning..."
      );

      display.display();


      // Remove old scan results first.
      WiFi.scanDelete();


      wifiCount =
        WiFi.scanNetworks(
          false,   // synchronous
          true     // show hidden networks
        );


      wifiIndex = 0;

      wifiScanned = true;
    }


    // ----------------------------------------------------------
    // DRAW WIFI LIST
    // ----------------------------------------------------------

    display.clearDisplay();

    drawHeader("WIFI");


    if (wifiCount <= 0) {

      display.setCursor(
        0,
        20
      );

      display.print(
        "No networks"
      );

      display.setCursor(
        0,
        42
      );

      display.print(
        "C = rescan"
      );

    } else {

      // Show up to 4 networks.
      // Four rows leave room for the footer.

      int start =
        (wifiIndex / 4) * 4;


      for (
        int i = 0;
        i < 4;
        i++
      ) {

        int index =
          start + i;


        if (index >= wifiCount)
          break;


        int y =
          17 + i * 10;


        // ------------------------------------------------------
        // SELECTION HIGHLIGHT
        // ------------------------------------------------------

        if (index == wifiIndex) {

          display.fillRect(
            0,
            y - 1,
            128,
            9,
            SSD1306_WHITE
          );

          display.setTextColor(
            SSD1306_BLACK
          );
        }


        // ------------------------------------------------------
        // SSID
        // ------------------------------------------------------

        String ssid =
          WiFi.SSID(index);

        if (ssid.length() == 0)
          ssid = "<hidden>";


        // Leave room on the right for signal meter.
        if (ssid.length() > 13)
          ssid =
            ssid.substring(0, 13);


        display.setCursor(
          0,
          y
        );

        display.print(
          index == wifiIndex
            ? "> "
            : "  "
        );

        display.print(
          ssid
        );


        // ------------------------------------------------------
        // SIGNAL STRENGTH
        // ------------------------------------------------------

        int rssi =
          WiFi.RSSI(index);


        // Convert RSSI into 0-4 bars.
        int bars = 0;

        if (rssi >= -55)
          bars = 4;

        else if (rssi >= -67)
          bars = 3;

        else if (rssi >= -75)
          bars = 2;

        else if (rssi >= -85)
          bars = 1;

        else
          bars = 0;


        // Four tiny bars on the right.
        // x positions: 105, 111, 117, 123

        for (
          int b = 0;
          b < 4;
          b++
        ) {

          int barHeight =
            2 + b * 2;

          int barX =
            105 + b * 6;

          int barY =
            y + 7 - barHeight;


          if (b < bars) {

            display.fillRect(
              barX,
              barY,
              4,
              barHeight,
              SSD1306_WHITE
            );

          } else {

            display.drawRect(
              barX,
              barY,
              4,
              barHeight,
              SSD1306_WHITE
            );
          }
        }


        // Restore normal text color.
        display.setTextColor(
          SSD1306_WHITE
        );
      }
    }


    // ----------------------------------------------------------
    // FOOTER
    // ----------------------------------------------------------

    display.setCursor(
      0,
      57
    );

    if (wifiCount > 0) {

      display.print(
        "U/D select D=connect"
      );

    } else {

      display.print(
        "C=rescan *=back"
      );
    }


    display.display();


    // ==========================================================
    // JOYSTICK NAVIGATION
    // ==========================================================

    int vy =
      joyVertical();


    if (
      vy < 0 &&
      wifiCount > 0
    ) {

      wifiIndex--;

      if (wifiIndex < 0)
        wifiIndex =
          wifiCount - 1;
    }


    if (
      vy > 0 &&
      wifiCount > 0
    ) {

      wifiIndex++;

      if (
        wifiIndex >= wifiCount
      ) {

        wifiIndex = 0;
      }
    }


    // ==========================================================
    // KEYS
    // ==========================================================

    char key =
      getKey();


    // ----------------------------------------------------------
    // RESCAN
    // ----------------------------------------------------------

    if (key == 'C') {

      WiFi.scanDelete();

      wifiIndex = 0;
      wifiCount = 0;

      wifiScanned = false;

      return;
    }


    // ----------------------------------------------------------
    // BACK
    // ----------------------------------------------------------

    if (key == '*') {

      WiFi.scanDelete();

      wifiIndex = 0;
      wifiCount = 0;

      wifiScanned = false;

      returnHome();

      return;
    }


    // ----------------------------------------------------------
    // SELECT NETWORK
    // ----------------------------------------------------------

    if (
      key == 'D' &&
      wifiCount > 0 &&
      wifiIndex < wifiCount
    ) {

      String ssid =
        WiFi.SSID(wifiIndex);


      // Hidden networks don't have an SSID
      // that we can automatically connect to.
      if (ssid.length() == 0) {

        showMessage(
          "HIDDEN NETWORK",
          "Not supported",
          1000
        );

        return;
      }


      wifiTargetSSID = ssid;

      wifiPassword = "";

      wifiCapsOn = false;

      wifiPasswordIndex = 0;
      wifiChoosingPassword = true;

      resetT9();

      return;
    }
}