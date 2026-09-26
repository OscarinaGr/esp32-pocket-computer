#include <Arduino.h>

#include "config.h"
#include "core/app_state.h"

#include "hardware/hardware.h"
#include "hardware/display.h"
#include "hardware/keypad.h"
#include "hardware/joystick.h"
#include "hardware/sd_card.h"
#include "services/audio.h"

#include "apps/home.h"

#include "esp_bt.h"
#include <SD.h>

// ============================================================
// MP3 PLAYER - MINIMAL RECREATION
// ============================================================

#define MAX_TRACKS 50

String tracks[MAX_TRACKS];
int trackCount = 0;
int selectedTrack = 0;
int currentTrack = -1;

enum PlayerScreen {
    SCREEN_BROWSER,
    SCREEN_NOW_PLAYING
};

PlayerScreen screen = SCREEN_BROWSER;

bool playing = false;

// ============================================================
// LOAD /music
// ============================================================

void loadTracks() {

    trackCount = 0;

    File root = SD.open("/music");

    if (!root || !root.isDirectory()) {
        Serial.println("MP3: failed to open /music");
        return;
    }

    File entry = root.openNextFile();

    while (entry && trackCount < MAX_TRACKS) {

        if (!entry.isDirectory()) {

            String name = entry.name();

            if (name.endsWith(".mp3") ||
                name.endsWith(".MP3")) {

                tracks[trackCount] = name;

                Serial.print("MP3 [");
                Serial.print(trackCount);
                Serial.print("] ");
                Serial.println(name);

                trackCount++;
            }
        }

        entry.close();
        entry = root.openNextFile();
    }

    root.close();

    Serial.print("MP3: ");
    Serial.print(trackCount);
    Serial.println(" tracks");
}

// ============================================================
// DISPLAY
// ============================================================

void drawBrowser() {

    display.clearDisplay();

    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(0, 0);
    display.println("MUSIC");

    display.drawLine(
        0, 9,
        127, 9,
        SSD1306_WHITE
    );

    if (trackCount == 0) {

        display.setCursor(0, 25);
        display.println("No MP3 files");

        display.display();
        return;
    }

    int first = selectedTrack;

    if (first > trackCount - 4)
        first = trackCount - 4;

    if (first < 0)
        first = 0;

    for (int i = 0; i < 4; i++) {

        int index = first + i;

        if (index >= trackCount)
            break;

        display.setCursor(0, 13 + i * 12);

        if (index == selectedTrack)
            display.print("> ");
        else
            display.print("  ");

        String name = tracks[index];

        if (name.length() > 19)
            name = name.substring(0, 19);

        display.println(name);
    }

    display.display();
}

// ============================================================

void drawNowPlaying() {

    display.clearDisplay();

    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(0, 0);
    display.println("NOW PLAYING");

    display.drawLine(
        0, 9,
        127, 9,
        SSD1306_WHITE
    );

    if (currentTrack >= 0 &&
        currentTrack < trackCount) {

        String name = tracks[currentTrack];

        if (name.length() > 21)
            name = name.substring(0, 21);

        display.setCursor(0, 20);
        display.println(name);
    }

    display.setCursor(0, 40);

    if (playing)
        display.println("PLAYING");
    else
        display.println("STOPPED");

    display.setCursor(0, 55);
    display.println("D:Play  #:Stop");

    display.display();
}

// ============================================================
// PLAY TRACK
// ============================================================

void playSelected() {

    if (trackCount == 0)
        return;

    currentTrack = selectedTrack;

    String path =
        "/music/" + tracks[currentTrack];

    Serial.print("MP3: playing ");
    Serial.println(path);

    if (audioPlay(path.c_str())) {

        playing = true;
        screen = SCREEN_NOW_PLAYING;

        drawNowPlaying();

    } else {

        Serial.println("MP3: play failed");
    }
}

// ============================================================
// NEXT
// ============================================================

void nextTrack() {

    if (trackCount == 0)
        return;

    selectedTrack++;

    if (selectedTrack >= trackCount)
        selectedTrack = 0;

    playSelected();
}

// ============================================================
// PREVIOUS
// ============================================================

void previousTrack() {

    if (trackCount == 0)
        return;

    selectedTrack--;

    if (selectedTrack < 0)
        selectedTrack = trackCount - 1;

    playSelected();
}

// ============================================================
// STOP
// ============================================================

void stopTrack() {

    audioStop();

    playing = false;

    screen = SCREEN_BROWSER;

    selectedTrack = currentTrack;

    drawBrowser();
}

// ============================================================
// KEYPAD
//
// D = select / play
// # = stop
// 6 = next
// 4 = previous
// ============================================================

void handleKey(char key) {

    if (!key)
        return;

    // --------------------------------------------------------
    // BROWSER
    // --------------------------------------------------------

    if (screen == SCREEN_BROWSER) {

        switch (key) {

            case 'D':
                playSelected();
                break;

            case '#':
                // nothing
                break;
        }

        return;
    }

    // --------------------------------------------------------
    // NOW PLAYING
    // --------------------------------------------------------

    switch (key) {

        case 'D':

            if (playing) {

                // Current audio backend has no pause API.
                // For now D restarts the current track.
                playSelected();

            } else {

                playSelected();
            }

            break;

        case '#':
            stopTrack();
            break;

        case '6':
            nextTrack();
            break;

        case '4':
            previousTrack();
            break;
    }
}

// ============================================================
// JOYSTICK
// ============================================================

void handleJoystick() {

    if (screen != SCREEN_BROWSER)
        return;

    int direction =
        joyVertical(180);

    if (direction == 1) {

        selectedTrack++;

        if (selectedTrack >= trackCount)
            selectedTrack = trackCount - 1;

        drawBrowser();
    }

    else if (direction == -1) {

        selectedTrack--;

        if (selectedTrack < 0)
            selectedTrack = 0;

        drawBrowser();
    }
}

// ============================================================
// SETUP
// ============================================================

void setup() {

    Serial.begin(115200);
    delay(500);

    // Release BLE memory because we're using Bluetooth Classic A2DP.
    esp_bt_controller_mem_release(ESP_BT_MODE_BLE);

    // Real hardware initialization.
    initHardware();
    
    Serial.println("HOME TEST: before joyVertical");
    joyVertical();
    Serial.println("HOME TEST: after joyVertical");

    Serial.println("HOME TEST: before joyHorizontal");
    joyHorizontal();
    Serial.println("HOME TEST: after joyHorizontal");

    Serial.println("HOME TEST: before getKey");
    char testKey = getKey();
    Serial.print("HOME TEST: after getKey = ");
    Serial.println(testKey);

    testHomeLogic();

    if (!isSDReady()) {
        Serial.println("SD FAILED");
        return;
    }

    // Bluetooth audio.
    if (!initAudio()) {
        Serial.println("AUDIO FAILED");
        return;
    }

    // Build the music list.
    loadTracks();

    // Start in browser.
    screen = SCREEN_BROWSER;
    selectedTrack = 0;
    currentTrack = -1;
    playing = false;

    drawBrowser();

    Serial.println();
    Serial.println("==========================");
    Serial.println(" MINIMAL MP3 PLAYER");
    Serial.println("==========================");
    Serial.println("Joystick Up/Down = browse");
    Serial.println("D = play");
    Serial.println("6 = next");
    Serial.println("4 = previous");
    Serial.println("# = stop");
}

// ============================================================
// LOOP
// ============================================================

void loop() {

    // Keep Bluetooth/MP3 pipeline alive.
    audioUpdate();

    // Keypad.
    char key = getKey();

    if (key)
        handleKey(key);

    // Joystick.
    handleJoystick();

    delay(5);
}