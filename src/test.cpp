#include <Arduino.h>

#include "services/audio.h"
#include "hardware/sd_card.h"

void setup() {

    Serial.begin(115200);
    delay(1000);

    Serial.println();
    Serial.println("==============================");
    Serial.println("      AUDIO SERVICE TEST");
    Serial.println("==============================");

    initSD();

    if (!isSDReady()) {
        Serial.println("TEST: SD FAILED");
        return;
    }

    Serial.println("TEST: SD READY");

    if (!initAudio()) {
        Serial.println("TEST: AUDIO FAILED");
        return;
    }

    Serial.println("TEST: BLUETOOTH READY");

    if (!audioPlay("/music/test.mp3")) {
        Serial.println("TEST: PLAY FAILED");
        return;
    }

    Serial.println("TEST: PLAYBACK STARTED");
}

void loop() {

    audioUpdate();

    delay(1);
}