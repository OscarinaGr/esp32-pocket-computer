#include <Wire.h>
#include "../config.h"
#include "display.h"
#include "sd_card.h"
#include "rtc.h"
#include "hardware.h"

void initHardware() {
    Wire.begin(SDA_PIN, SCL_PIN);

    initDisplay();
    initSD();
    initRTC();
}