#include "calendar.h"

#include "../hardware/display.h"
#include "../hardware/rtc.h"

#include "../hardware/sd_card.h"
#include <SD.h>

#include "../hardware/keypad.h"
#include "../core/navigation.h"

// ============================================================
// CALENDAR
// ============================================================

void handleCalendar() {

  DateTime now = rtc.now();

  display.clearDisplay();

  drawHeader("CALENDAR");

  display.setTextSize(2);

  char date[20];

  sprintf(
    date,
    "%02d/%02d/%04d",
    now.day(),
    now.month(),
    now.year()
  );

  printCentered(
    String(date),
    18
  );

  display.setTextSize(1);

  const char* days[] = {

    "Sunday",
    "Monday",
    "Tuesday",
    "Wednesday",
    "Thursday",
    "Friday",
    "Saturday"

  };

  printCentered(
    days[now.dayOfTheWeek()],
    38
  );


  // ----------------------------------------------------------
  // SCHEDULE
  // ----------------------------------------------------------

  if (SD.exists("/schedule.txt")) {

    File f = SD.open("/schedule.txt");

    if (f) {

      String line = f.readStringUntil('\n');

      line.trim();

      display.setCursor(2, 51);

      display.print(
        "Next: "
      );

      display.print(
        line.substring(0, 18)
      );

      f.close();
    }

  } else {

    display.setCursor(2, 51);

    display.print(
      "No schedule.txt"
    );
  }


  display.display();


  char key = getKey();

  if (key == '*') {

    returnHome();
  }
}

