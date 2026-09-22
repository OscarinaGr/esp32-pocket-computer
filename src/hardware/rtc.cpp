#include <RTClib.h>
#include "../config.h"
#include "rtc.h"
#include "display.h"

RTC_DS3231 rtc;

void initRTC() {
  if (!rtc.begin()) {

    Serial.println("RTC NOT FOUND");

    showMessage(
      "RTC ERROR",
      "Check DS3231",
      1000
    );

  } else {

    if (RTC_ADJUST_ON_BOOT) {

      Serial.println("RTC adjusting time");

      // Set RTC to compile time only if it lost power.
      rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    }
  }
}