
// ============================================================
// AUDIO SERVICE
// ============================================================

#include "audio.h"

#include "../config.h"
#include "../hardware/sd_card.h"
#include "../hardware/display.h"

#include "AudioTools.h"
#include "AudioTools/Communication/A2DPStream.h"

// ============================================================
// AUDIO OBJECTS
// ============================================================

// IMPORTANT:
// Keep A2DPStream global because it is the Bluetooth output object,
// but DO NOT make MP3DecoderHelix global.
//
// MP3DecoderHelix has been observed to crash during ESP32 global
// initialization, so the MP3 pipeline is owned lazily by mp3_player.cpp.

A2DPStream bluetoothOutput;

// ============================================================
// ACCESSORS
// ============================================================

A2DPStream& getBluetoothOutput() {
    return bluetoothOutput;
}

// ============================================================
// STATE
// ============================================================

static bool audioReady = false;

// ============================================================
// INITIALIZATION
// ============================================================

bool initAudio() {

    if (audioReady) {
        return true;
    }

    if (!isSDReady()) {

        Serial.println(
            "AUDIO: SD not ready"
        );

        return false;
    }

    Serial.println(
        "Initializing Bluetooth audio..."
    );

    AudioToolsLogger.begin(
        Serial,
        AudioToolsLogLevel::Info
    );

    auto config =
        bluetoothOutput.defaultConfig(
            TX_MODE
        );

    config.name =
        "Robot Airbuds T30";

    config.silence_on_nodata =
        true;

    // Keep automatic reconnect disabled while testing.
    //
    // With auto_reconnect enabled, the library may attempt to connect
    // directly to a previously stored address instead of performing
    // discovery by device name.

    config.auto_reconnect =
        false;

    Serial.println(
        "Starting A2DP..."
    );

    bool started = false;
    const int maxAttempts = 3;

    for (
        int attempt = 1;
        attempt <= maxAttempts && !started;
        attempt++
    ) {

        Serial.print(
            "AUDIO: connect attempt "
        );

        Serial.print(attempt);
        Serial.print("/");
        Serial.println(maxAttempts);

        started =
            bluetoothOutput.begin(
                config
            );

        if (!started) {

            Serial.println(
                "AUDIO: A2DP connect attempt failed"
            );

            showMessage(
                "BT RETRY",
                String("Attempt ") + attempt + "/" + maxAttempts,
                800
            );

            delay(1500);
        }
    }

    if (!started) {

        Serial.println(
            "AUDIO: A2DP initialization failed"
        );

        showMessage(
            "BT FAILED",
            "Check pairing mode",
            1500
        );

        return false;
    }

    Serial.println(
        "Bluetooth audio ready"
    );

    audioReady = true;

    return true;
}

// ============================================================
// STATE QUERY
// ============================================================

bool isAudioReady() {
    return audioReady;
}