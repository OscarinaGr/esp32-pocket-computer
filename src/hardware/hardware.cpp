#include <Wire.h>
#include "../config.h"
#include "hardware.h"

void initHardware() {
    
    Wire.begin(SDA_PIN, SCL_PIN);

    initDisplay();
    initSD();
    initRTC();
    initButtons();
    initJoystick();
}