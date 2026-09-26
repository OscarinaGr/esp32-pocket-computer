// ============================================================
// AUDIO SERVICE
// ============================================================

#include "audio.h"

#include "../config.h"
#include "../hardware/sd_card.h"
#include "../hardware/display.h"

#include "AudioTools.h"
#include "AudioTools/Communication/A2DPStream.h"
#include "AudioTools/AudioCodecs/CodecMP3Helix.h"

// ============================================================
// BLUETOOTH AUDIO OBJECT
// ============================================================

A2DPStream bluetoothOutput;

// ============================================================
// ACCESSOR
// ============================================================

A2DPStream& getBluetoothOutput() {
    return bluetoothOutput;
}

// ============================================================
// AUDIO STATE
// ============================================================

static bool audioReady = false;
static bool audioPlaying = false;

static File audioFile;

// ============================================================
// LAZY MP3 DECODER
// ============================================================

static MP3DecoderHelix& getMP3Decoder() {

    static MP3DecoderHelix decoder;

    return decoder;
}

// ============================================================
// DECODER STREAM
// ============================================================

static EncodedAudioStream& getDecoderStream() {

    static EncodedAudioStream decoderStream(
        &bluetoothOutput,
        &getMP3Decoder()
    );

    return decoderStream;
}

// ============================================================
// AUDIO COPIER
// ============================================================

static StreamCopy& getAudioCopier() {

    static StreamCopy copier(
        getDecoderStream(),
        audioFile
    );

    return copier;
}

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
                String("Attempt ") +
                attempt +
                "/" +
                maxAttempts,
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

// ============================================================
// PLAY MP3
// ============================================================

bool audioPlay(const char* path) {

    if (!audioReady) {

        Serial.println(
            "AUDIO: Bluetooth not ready"
        );

        return false;
    }

    if (!isSDReady()) {

        Serial.println(
            "AUDIO: SD not ready"
        );

        return false;
    }

    // Stop anything currently playing.

    audioStop();

    Serial.print(
        "AUDIO: opening "
    );

    Serial.println(path);

    // IMPORTANT:
    // SD access goes through our existing SD service.

    audioFile =
        sdOpenFile(path);

    if (!audioFile) {

        Serial.println(
            "AUDIO: failed to open MP3"
        );

        return false;
    }

    Serial.print(
        "AUDIO: file size = "
    );

    Serial.println(
        audioFile.size()
    );

    // Start decoder.

    if (!getDecoderStream().begin()) {

        Serial.println(
            "AUDIO: decoder stream failed"
        );

        audioFile.close();

        return false;
    }

    audioPlaying = true;

    Serial.println(
        "AUDIO: playback started"
    );

    return true;
}

// ============================================================
// UPDATE
// ============================================================

void audioUpdate() {

    if (!audioPlaying) {
        return;
    }

    if (!audioFile) {

        audioPlaying = false;

        return;
    }

    // Feed MP3 data:
    //
    // SD File
    //    ↓
    // StreamCopy
    //    ↓
    // MP3DecoderHelix
    //    ↓
    // Bluetooth A2DP
    //    ↓
    // Robot Airbuds T30

    getAudioCopier().copy();

    // Check EOF.

    if (!audioFile.available()) {

        Serial.println(
            "AUDIO: playback finished"
        );

        audioStop();
    }
}

// ============================================================
// STOP
// ============================================================

void audioStop() {

    if (!audioPlaying && !audioFile) {
        return;
    }

    audioPlaying = false;

    if (audioFile) {
        audioFile.close();
    }

    Serial.println(
        "AUDIO: playback stopped"
    );
}