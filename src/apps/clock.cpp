#include "clock.h"

#include "../hardware/display.h"
#include "../hardware/rtc.h"
#include "../hardware/buttons.h"
#include "../hardware/keypad.h"

#include "../core/navigation.h"

// ============================================================
// CLOCK SETTINGS
// ============================================================

void handleClockSettings() {

  static bool editing = false;

  static String input = "";


  display.clearDisplay();

  drawHeader(
    "CLOCK SET"
  );


  if (!editing) {

    display.setCursor(
      0,
      20
    );

    display.println(
      "1 = set time"
    );

    display.println();

    display.println(
      "Format:"
    );

    display.println(
      "HHMMSS"
    );

    display.display();


    char key =
      getKey();


    if (key == 'D') {

      editing = true;

      input = "";
    }


    if (key == '*') {

      returnHome();
    }

    return;
  }


  display.setCursor(
    0,
    20
  );

  display.println(
    "Enter HHMMSS:"
  );

  display.setCursor(
    0,
    35
  );

  display.println(
    input
  );

  display.setCursor(
    0,
    50
  );

  display.print(
    "C=del 1=ok 2=cancel"
  );

  display.display();


  char key = keypad.getKey();

  if (!key) {
    if (buttonPressed(BUTTON_1)) key = 'D';
    else if (buttonPressed(BUTTON_2)) key = '*';
  }


  if (
    key >= '0' &&
    key <= '9'
  ) {

    if (input.length() < 6)
      input += key;
  }


  if (key == 'C') {

    if (input.length() > 0) {
      input.remove(input.length() - 1);
    }
  }


  if (key == '*') {

    editing = false;

    input = "";

    return;
  }


  if (
    key == 'D' &&
    input.length() == 6
  ) {

    int h =
      input.substring(
        0,
        2
      ).toInt();

    int m =
      input.substring(
        2,
        4
      ).toInt();

    int s =
      input.substring(
        4,
        6
      ).toInt();


    DateTime now =
      rtc.now();


    if (
      h < 24 &&
      m < 60 &&
      s < 60
    ) {

      rtc.adjust(
        DateTime(
          now.year(),
          now.month(),
          now.day(),
          h,
          m,
          s
        )
      );

      showMessage(
        "CLOCK UPDATED",
        "",
        1000
      );
    }


    editing = false;

    input = "";
  }
}


