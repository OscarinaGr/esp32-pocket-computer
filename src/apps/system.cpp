#include "system.h"

#include "../hardware/joystick.h"
#include "../hardware/display.h"
#include "../hardware/buttons.h"
#include "../hardware/rtc.h"
#include "../hardware/sd_card.h"
#include "../hardware/keypad.h"

#include "../core/navigation.h"

// ============================================================
// SYSTEM INFORMATION
// ============================================================

void handleSystem() {

  static int page = 0;

  display.clearDisplay();

  drawHeader("SYSTEM");


  if (page == 0) {

    display.setCursor(0, 17);

    display.print(
      "Chip: ESP32"
    );

    display.setCursor(0, 27);

    display.print(
      "CPU: "
    );

    display.print(
      ESP.getCpuFreqMHz()
    );

    display.print(
      " MHz"
    );

    display.setCursor(0, 37);

    display.print(
      "Heap: "
    );

    display.print(
      ESP.getFreeHeap()
    );

    display.setCursor(0, 47);

    display.print(
      "Flash: "
    );

    display.print(
      ESP.getFlashChipSize()
    );

    display.print(
      " B"
    );

  }


  if (page == 1) {

    display.setCursor(0, 17);

    display.print(
      "Uptime:"
    );

    unsigned long sec =
      millis() / 1000;

    unsigned long min =
      sec / 60;

    unsigned long hr =
      min / 60;

    sec %= 60;

    min %= 60;

    display.setCursor(
      0,
      30
    );

    display.print(
      hr
    );

    display.print(
      "h "
    );

    display.print(
      min
    );

    display.print(
      "m "
    );

    display.print(
      sec
    );

    display.print(
      "s"
    );
  }


  if (page == 2) {

    display.setCursor(0, 17);

    display.print(
      "RTC Temp:"
    );

    display.setCursor(
      0,
      30
    );

    display.print(
      rtc.getTemperature()
    );

    display.print(
      " C"
    );
  }


  if (page == 3) {

    display.setCursor(
      0,
      17
    );

    display.print(
      "SD:"
    );

    if (isSDReady()) {

      display.setCursor(
        0,
        30
      );

      display.print(
        "Not detected"
      );

    } else {

      display.setCursor(
        0,
        30
      );

      display.print(
        "Detected"
      );
    }
  }


  display.setCursor(
    0,
    56
  );

  display.print(
    "L/R page  2 back"
  );

  display.display();


  int hx = joyHorizontal();

  if (hx < 0) {

    page--;

    if (page < 0)
      page = 3;
  }

  if (hx > 0) {

    page++;

    if (page > 3)
      page = 0;
  }


  if (getKey() == '*') {

    page = 0;

    returnHome();
  }
}




// ============================================================
// DIAGNOSTICS
// ============================================================

void handleDiagnostics() {

  static int page = 0;
  static char lastKeyPressed = 0;

  display.clearDisplay();

  drawHeader("DIAGNOSTICS");


  if (page == 0) {

    display.setCursor(0, 17);
    display.print("I2C SCANNER");

    display.setCursor(0, 27);
    display.print("1 = scan  2 = back");

    display.setCursor(0, 37);
    display.print("Expect OLED 0x3C");

    display.setCursor(0, 47);
    display.print("Expect RTC  0x68");
  }


  if (page == 1) {

    display.setCursor(0, 17);
    display.print("BUTTON TEST");

    display.setCursor(0, 29);
    display.print("B1(sel): ");
    display.print(
      digitalRead(BUTTON_1)
        ? "HIGH"
        : "LOW"
    );

    display.setCursor(0, 41);
    display.print("B2(bck): ");
    display.print(
      digitalRead(BUTTON_2)
        ? "HIGH"
        : "LOW"
    );
  }


  if (page == 2) {

    display.setCursor(0, 17);
    display.print("KEYPAD / JOYSTICK");

    display.setCursor(0, 29);
    display.print("Key: ");
    display.print(lastKeyPressed ? String(lastKeyPressed) : String("-"));

    display.setCursor(0, 41);

    display.print("X:");
    display.print(getJoystickX());

    display.print(" Y:");
    display.print(getJoystickY());
  }


  display.setCursor(
    0,
    56
  );

  display.print(
    "L/R page  2 back"
  );

  display.display();


  char key = keypad.getKey();

  bool b1 = false;
  bool b2 = false;

  if (!key) {

    if (buttonPressed(BUTTON_1)) { key = 'D'; b1 = true; }
    else if (buttonPressed(BUTTON_2)) { key = '*'; b2 = true; }
  }

  if (key) {

    lastKeyPressed = b1 ? '1' : (b2 ? '2' : key);

    Serial.print(
      "Key: "
    );

    Serial.println(
      key
    );

    if (page == 0 && key == 'D') {

      scanI2C();
    }

    if (key == '*') {

      page = 0;

      returnHome();
    }
  }


  int hx = joyHorizontal();

  if (hx < 0) {

    page--;

    if (page < 0)
      page = 2;
  }

  if (hx > 0) {

    page++;

    if (page > 2)
      page = 0;
  }
}





// ============================================================
// I2C SCANNER
// ============================================================

void scanI2C() {

  display.clearDisplay();

  drawHeader("I2C SCAN");

  int found = 0;

  for (
    byte address = 1;
    address < 127;
    address++
  ) {

    Wire.beginTransmission(
      address
    );

    byte error =
      Wire.endTransmission();


    if (error == 0) {

      display.setCursor(
        0,
        18 + found * 9
      );

      display.print(
        "Found 0x"
      );

      if (address < 16)
        display.print("0");

      display.print(
        address,
        HEX
      );

      found++;

      if (found >= 5)
        break;
    }
  }


  if (found == 0) {

    display.setCursor(
      0,
      25
    );

    display.println(
      "Nothing found"
    );
  }


  display.display();

  delay(1500);
}

