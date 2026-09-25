#pragma once

// ============================================================
// MP3 PLAYER - PUBLIC INTERFACE
//
// High-level MP3 player app: playlist browsing (folders under
// /music on the SD card), playback control, shuffle, repeat,
// 2x speed, volume/mute, and an OLED "now playing" screen.
//
// Integration:
//   - Call mp3PlayerInit() once, after the SD card and display
//     are already initialized (see sd_card.cpp / display.cpp).
//   - Call mp3PlayerEnterMenu() whenever this app becomes the
//     active app (re-scans /music for playlists).
//   - Call mp3PlayerUpdate() every loop() iteration while this
//     app should be running (playback continues even while a
//     menu is on screen, since streaming isn't screen-gated).
//   - Call mp3PlayerDraw() whenever the screen should repaint.
//   - Forward button/input events to mp3PlayerHandleInput().
// ============================================================

#include <Arduino.h>

enum PlayerAction {
    // Menu navigation (playlist list / track list)
    PLAYER_NAV_UP,
    PLAYER_NAV_DOWN,
    PLAYER_NAV_SELECT,
    PLAYER_NAV_BACK,

    // Transport
    PLAYER_PLAY_PAUSE,
    PLAYER_STOP,
    PLAYER_NEXT,
    PLAYER_PREV,

    // Seek within the current track
    PLAYER_SEEK_FORWARD,
    PLAYER_SEEK_BACKWARD,

    // Volume
    PLAYER_VOLUME_UP,
    PLAYER_VOLUME_DOWN,
    PLAYER_MUTE_TOGGLE,

    // Modes
    PLAYER_SPEED_TOGGLE,        // 1x <-> 2x
    PLAYER_REPEAT_TOGGLE,       // off -> one -> all -> off
    PLAYER_SHUFFLE_TOGGLE,      // shuffle within current playlist
    PLAYER_SHUFFLE_ALL_TOGGLE   // shuffle across every playlist/folder
};

enum RepeatMode {
    REPEAT_OFF,
    REPEAT_ONE,
    REPEAT_ALL
};

void mp3PlayerInit();
void mp3PlayerEnterMenu();
void mp3PlayerUpdate();
void mp3PlayerDraw();
void mp3PlayerHandleInput(PlayerAction action);
bool mp3PlayerIsActive();

void handleMP3Player();