
// ============================================================
// AUDIO SERVICE
// ============================================================

#include "audio.h"

#include "../config.h"
#include "../hardware/sd_card.h"

#include <SD.h>

#include "AudioTools.h"
#include "AudioTools/Communication/A2DPStream.h"
#include "AudioTools/AudioCodecs/CodecMP3Helix.h"

// ============================================================
// AUDIO OBJECT ACCESSORS
// ============================================================
// These are function-local static objects.
//
// IMPORTANT:
// Do NOT make MP3DecoderHelix a global object.
// Its constructor was crashing during global initialization,
// before setup() even started.
//
// Function-local static objects are constructed only when
// these functions are first called, which happens from
// initAudio() after the ESP32 has entered setup().
// ============================================================

A2DPStream& getBluetoothOutput() {

    static A2DPStream bluetoothOutput;

    return bluetoothOutput;
}


MP3DecoderHelix& getMP3Decoder() {

    static MP3DecoderHelix mp3Decoder;

    return mp3Decoder;
}


EncodedAudioStream& getDecoderStream() {

    static EncodedAudioStream decoderStream(
        &getBluetoothOutput(),
        &getMP3Decoder()
    );

    return decoderStream;
}


StreamCopy& getCopier() {

    static StreamCopy copier;

    return copier;
}


// File is fine as a global object.
File audioFile;

// ============================================================
// STATE
// ============================================================

static bool audioReady = false;
static bool audioPlaying = false;

// ============================================================
// INITIALIZATION
// ============================================================

bool initAudio() {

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

    A2DPStream& bluetoothOutput =
        getBluetoothOutput();

    auto config =
        bluetoothOutput.defaultConfig(
            TX_MODE
        );

    config.name =
        "Robot Airbuds T30";

    config.silence_on_nodata =
        true;

    config.auto_reconnect =
        true;

    Serial.println(
        "Starting A2DP..."
    );

    bool started =
        bluetoothOutput.begin(
            config
        );

    if (!started) {

        Serial.println(
            "AUDIO: A2DP initialization failed"
        );

        return false;
    }

    Serial.println(
        "Bluetooth audio ready"
    );

    // This constructs MP3DecoderHelix and
    // EncodedAudioStream here, during setup(),
    // instead of during global initialization.
    EncodedAudioStream& decoderStream =
        getDecoderStream();

    decoderStream.begin();

    // Make sure the StreamCopy object is also
    // initialized only after setup() has started.
    getCopier();

    audioReady = true;

    return true;
}

// ============================================================
// PLAY MP3
// ============================================================

bool audioPlay(
    const char* path
) {

    if (!audioReady) {

        Serial.println(
            "AUDIO: Not initialized"
        );

        return false;
    }

    if (audioPlaying) {
        audioStop();
    }

    if (!sdFileExists(path)) {

        Serial.print(
            "AUDIO: File not found: "
        );

        Serial.println(path);

        return false;
    }

    Serial.print(
        "AUDIO: Playing "
    );

    Serial.println(path);

    audioFile =
        SD.open(path);

    if (!audioFile) {

        Serial.println(
            "AUDIO: Failed to open file"
        );

        return false;
    }

    EncodedAudioStream& decoderStream =
        getDecoderStream();

    StreamCopy& copier =
        getCopier();

    // Feed the MP3 file into the decoder.
    copier.begin(
        decoderStream,
        audioFile
    );

    audioPlaying = true;

    return true;
}

// ============================================================
// STOP
// ============================================================

void audioStop() {

    if (!audioPlaying)
        return;

    Serial.println(
        "AUDIO: Stopping"
    );

    audioPlaying = false;

    if (audioFile) {
        audioFile.close();
    }
}

// ============================================================
// UPDATE
// ============================================================

void audioUpdate() {

    if (!audioReady)
        return;

    if (!audioPlaying)
        return;

    StreamCopy& copier =
        getCopier();

    if (!copier.copy()) {

        Serial.println(
            "AUDIO: Playback finished"
        );

        audioStop();
    }
}