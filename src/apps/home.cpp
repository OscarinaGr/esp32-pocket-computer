#include "home.h"


#include "core/app_state.h"
#include "hardware/display.h"
#include "hardware/rtc.h"
#include "hardware/joystick.h"
#include "hardware/keypad.h"

#include "mp3_player.h"

// ============================================================
// HOME MENU (paged)
// ============================================================
namespace {

    const char* homePage0[] = {
        "Calendar",
        "Notes",
        "Files",
        "WiFi",
        "Calculator",
        "Games",
        "System",
        "Diagnostics"
    };

    constexpr int HOME_PAGE0_COUNT =
        sizeof(homePage0) / sizeof(homePage0[0]);

    const char* homePage1[] = {
        "WikiReader",
        "MP3 Player"
    };

    constexpr int HOME_PAGE1_COUNT =
        sizeof(homePage1) / sizeof(homePage1[0]);

    constexpr int HOME_PAGE_COUNT = 2;

    int homePageIndex = 0;
    int homeMenuIndex = 0;

}

// ============================================================
// HOME
// ============================================================



void drawHome() {

  display.clearDisplay();

  DateTime now = rtc.now();

  char timeBuffer[10];

  sprintf(
    timeBuffer,
    "%02d:%02d:%02d",
    now.hour(),
    now.minute(),
    now.second()
  );

  display.setTextSize(2);

  printCentered(
    String(timeBuffer),
    0
  );

  display.setTextSize(1);

  char dateBuffer[20];

  sprintf(
    dateBuffer,
    "%02d/%02d/%04d",
    now.day(),
    now.month(),
    now.year()
  );

  display.setCursor(2, 18);
  display.print(dateBuffer);

  // Page indicator, right-aligned on the date row so it never
  // collides with the big clock text above it.
  char pageBuf[8];

  sprintf(
    pageBuf,
    "P%d/%d",
    homePageIndex + 1,
    HOME_PAGE_COUNT
  );

  int16_t px1, py1;
  uint16_t pw, ph;

  display.getTextBounds(
    pageBuf, 0, 18, &px1, &py1, &pw, &ph
  );

  display.setCursor(128 - pw - 2, 18);
  display.print(pageBuf);


  // ----------------------------------------------------------
  // MENU
  // ----------------------------------------------------------

  const char** items;
  int count;

  if (homePageIndex == 0) {
    items = homePage0;
    count = HOME_PAGE0_COUNT;
  } else {
    items = homePage1;
    count = HOME_PAGE1_COUNT;
  }

  int start =
    (homeMenuIndex / 4) * 4;

  for (int i = 0; i < 4; i++) {

    int index = start + i;

    if (index >= count)
      break;

    int y = 30 + i * 8;

    if (index == homeMenuIndex) {

      display.fillRect(
        0,
        y - 1,
        128,
        8,
        SSD1306_WHITE
      );

      display.setTextColor(
        SSD1306_BLACK
      );

    } else {

      display.setTextColor(
        SSD1306_WHITE
      );
    }

    display.setCursor(3, y);

    display.print(
      index == homeMenuIndex ? "> " : "  "
    );

    display.print(
      items[index]
    );

    display.setTextColor(
      SSD1306_WHITE
    );
  }

  display.display();
}


void handleHome() {

  static unsigned long lastDraw = 0;

  if (millis() - lastDraw > 200) {

    drawHome();

    lastDraw = millis();
  }


  int count =
    (homePageIndex == 0) ? HOME_PAGE0_COUNT : HOME_PAGE1_COUNT;


  int vy = joyVertical();

  if (vy < 0) {

    homeMenuIndex--;

    if (homeMenuIndex < 0)
      homeMenuIndex = count - 1;
  }

  if (vy > 0) {

    homeMenuIndex++;

    if (homeMenuIndex >= count)
      homeMenuIndex = 0;
  }


  int hx = joyHorizontal();

  if (hx != 0) {

    homePageIndex += hx;

    if (homePageIndex < 0)
      homePageIndex = HOME_PAGE_COUNT - 1;

    if (homePageIndex >= HOME_PAGE_COUNT)
      homePageIndex = 0;

    homeMenuIndex = 0;
  }


  char key = getKey();

  if (key == 'D') {

    if (homePageIndex == 0) {

      switch (homeMenuIndex) {

        case 0:
          currentApp = APP_CALENDAR;
          break;

        case 1:
          currentApp = APP_NOTES;
          break;

        case 2:
          currentApp = APP_FILE_BROWSER;
          break;

        case 3:
          currentApp = APP_WIFI;
          break;

        case 4:
          currentApp = APP_CALCULATOR;
          break;

        case 5:
          currentApp = APP_GAMES;
          break;

        case 6:
          currentApp = APP_SYSTEM;
          break;

        case 7:
          currentApp = APP_DIAGNOSTICS;
          break;
      }

    } else if (homePageIndex == 1) {

      switch (homeMenuIndex) {
        case 0:
          currentApp = APP_WIKIREADER;
          break;

        case 1:
          enterMP3Player();
          break;
      }
    }
  }
}

void testHomeLogic() {

    static unsigned long lastDraw = 0;

    if (millis() - lastDraw > 200) {
        drawHome();
        lastDraw = millis();
    }

    int count =
        (homePageIndex == 0)
        ? 8
        : 2;

    int vy = joyVertical();

    if (vy < 0) {
        homeMenuIndex--;

        if (homeMenuIndex < 0)
            homeMenuIndex = count - 1;
    }

    if (vy > 0) {
        homeMenuIndex++;

        if (homeMenuIndex >= count)
            homeMenuIndex = 0;
    }

    int hx = joyHorizontal();

    if (hx != 0) {
        homePageIndex += hx;

        if (homePageIndex < 0)
            homePageIndex = 1;

        if (homePageIndex >= 2)
            homePageIndex = 0;

        homeMenuIndex = 0;
    }

    // IMPORTANT: no getKey()
    // IMPORTANT: no currentApp
    // IMPORTANT: no enterMP3Player()
}