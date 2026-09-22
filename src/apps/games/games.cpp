#include "games.h"

#include <Arduino.h>

#include "../../hardware/display.h"
#include "../../hardware/joystick.h"
#include "../../hardware/keypad.h"

#include "../../core/app_state.h"
#include "../../core/navigation.h"

#include "game_scores.h"

// ============================================================
// GAME HANDLERS
// ============================================================
//
// These should already exist in their respective modules.
// Change these includes/names if your current game structure
// uses different names.
//

#include "snake.h"
#include "pong.h"
#include "flappy.h"

// ============================================================
// BUTTON PINS
// ============================================================
//
// NOTE: these appear unused now that input goes through
// getKey()/buttonPressed() in keypad.cpp. Left in place in
// case something else on your board still reads them directly;
// remove if they're truly dead.

#define SELECT_PIN 16
#define BACK_PIN   17

// ============================================================
// GAME LOGOS
// ============================================================
//
// 24x24 monochrome bitmaps.
//
// These are intentionally simple example logos so you can
// replace them later with your own artwork.
//

const unsigned char snakeLogo[] PROGMEM = {
    0x00, 0x00, 0x00,
    0x00, 0x38, 0x00,
    0x00, 0x44, 0x00,
    0x00, 0x82, 0x00,
    0x01, 0x01, 0x80,
    0x02, 0x00, 0x40,
    0x04, 0x00, 0x20,
    0x08, 0x00, 0x10,
    0x10, 0x00, 0x08,
    0x20, 0x00, 0x04,
    0x40, 0x00, 0x02,
    0x40, 0x00, 0x02,
    0x23, 0xFC, 0x04,
    0x14, 0x02, 0x08,
    0x08, 0x01, 0x10,
    0x04, 0x00, 0x20,
    0x02, 0x00, 0x40,
    0x01, 0x80, 0x80,
    0x00, 0x7F, 0x00,
    0x00, 0x01, 0x00,
    0x00, 0x3E, 0x00,
    0x00, 0x22, 0x00,
    0x00, 0x3E, 0x00,
    0x00, 0x00, 0x00
};

const unsigned char pongLogo[] PROGMEM = {
    0x80, 0x00, 0x01,
    0x80, 0x00, 0x01,
    0x80, 0x00, 0x01,
    0x80, 0x00, 0x01,
    0x80, 0x00, 0x01,
    0x80, 0x00, 0x01,
    0x80, 0x00, 0x01,
    0x80, 0x00, 0x01,

    0x00, 0x00, 0x00,

    0x00, 0x18, 0x00,
    0x00, 0x3C, 0x00,
    0x00, 0x18, 0x00,

    0x00, 0x00, 0x00,

    0x80, 0x00, 0x01,
    0x80, 0x00, 0x01,
    0x80, 0x00, 0x01,
    0x80, 0x00, 0x01,
    0x80, 0x00, 0x01,
    0x80, 0x00, 0x01,
    0x80, 0x00, 0x01,
    0x80, 0x00, 0x01,

    0x00, 0x00, 0x00,

    0x00, 0x00, 0x00
};

const unsigned char flappyLogo[] PROGMEM = {
    0x00, 0x00, 0x00,

    0x00, 0x18, 0x00,
    0x00, 0x3C, 0x00,
    0x00, 0x7E, 0x00,

    0x00, 0xFF, 0x00,
    0x01, 0xFF, 0x80,
    0x03, 0xFF, 0xC0,
    0x07, 0xFF, 0xE0,

    0x0F, 0xFF, 0xF8,
    0x1F, 0xFF, 0xFC,
    0x3F, 0xFF, 0xFE,

    0x7F, 0xFF, 0xFE,
    0x7F, 0xFF, 0xFC,

    0x3F, 0xFF, 0xF8,
    0x1F, 0xFF, 0xF0,

    0x0F, 0xF0, 0x00,
    0x07, 0xC0, 0x00,
    0x03, 0x80, 0x00,

    0x01, 0x80, 0x00,
    0x00, 0xC0, 0x00,

    0x00, 0x60, 0x00,
    0x00, 0x30, 0x00,
    0x00, 0x18, 0x00,
    0x00, 0x00, 0x00
};

// ============================================================
// GAME DATA
// ============================================================

enum GameIndex {
    GAME_SNAKE = 0,
    GAME_PONG,
    GAME_FLAPPY,
    GAME_COUNT
};

const char* gameNames[GAME_COUNT] = {
    "SNAKE",
    "PONG",
    "FLAPPY"
};

const unsigned char* gameLogos[GAME_COUNT] = {
    snakeLogo,
    pongLogo,
    flappyLogo
};

// Rename these to whatever your actual game entry points are
// called (e.g. runSnake(), snakeLoop(), etc).
//
// CHANGED: handlers now take the single key value read this
// frame in handleGames(), instead of each game calling
// getKey() itself. See handleGames() for why.
typedef void (*GameHandlerFn)(char key);

GameHandlerFn gameHandlers[GAME_COUNT] = {
    handleSnake,
    handlePong,
    handleFlappy
};

// Reset entry points, called once when a game is launched from
// the carousel so state doesn't start zero-initialized (this is
// what was making Snake report GAME_OVER on frame one -- nothing
// had ever called resetSnake()).
typedef void (*GameResetFn)();

GameResetFn gameResetters[GAME_COUNT] = {
    resetSnake,
    resetPong,
    resetFlappy
};

// ============================================================
// LAUNCHER STATE
// ============================================================

enum GameAppState {
    GAME_STATE_LAUNCHER,
    GAME_STATE_PLAYING
};

static GameAppState gameAppState = GAME_STATE_LAUNCHER;

static int selectedGame = 0;

static unsigned long lastInputTime = 0;
static unsigned long lastAnimationTime = 0;

static bool launcherInitialized = false;

static int animationOffset = 0;
static int animationDirection = 0;

// ============================================================
// INPUT
// ============================================================
//
// CHANGED: takes the key already read by handleGames() this
// frame instead of calling getKey() again. Joystick paging is
// unaffected -- it never went through getKey() to begin with.
static void handleGameLauncherInput(char key) {

    // Joystick paging
    int horizontal = joyHorizontal();

    if (horizontal < 0) {
        selectedGame = (selectedGame - 1 + GAME_COUNT) % GAME_COUNT;
        animationDirection = 1;
        animationOffset = 12;
        return;
    }

    if (horizontal > 0) {
        selectedGame = (selectedGame + 1) % GAME_COUNT;
        animationDirection = -1;
        animationOffset = 12;
        return;
    }

    // Keypad paging (mirrors joystick).
    //
    // IMPORTANT: 'D' is deliberately NOT bound here. getKey()
    // maps the physical B1 (select) button to 'D', so if 'D'
    // also meant "page right" here, pressing the select button
    // would page instead of selecting -- which is exactly the
    // bug this fixes. Only the literal keypad '6' key pages
    // right; 'D' falls through to the select check below.
    if (key == '4' || key == 'A') {
        selectedGame = (selectedGame - 1 + GAME_COUNT) % GAME_COUNT;
        animationDirection = 1;
        animationOffset = 12;
        return;
    }

    if (key == '6') {
        selectedGame = (selectedGame + 1) % GAME_COUNT;
        animationDirection = -1;
        animationOffset = 12;
        return;
    }

    // Select: keypad '#' or B1 (translated to 'D' by getKey()).
    if (key == '#' || key == 'D') {
        gameResetters[selectedGame]();
        gameAppState = GAME_STATE_PLAYING;
        return;
    }

    // Back: keypad '*' or B2 (translated to '*' by getKey()).
    if (key == '*') {
        currentApp = APP_HOME;
        return;
    }
}

// ============================================================
// DRAW GAME CARD
// ============================================================

static void drawGameCard(
    int gameIndex,
    int centerX,
    int y,
    bool selected
) {

    int cardWidth = 52;
    int cardHeight = 43;

    int left = centerX - cardWidth / 2;

    // --------------------------------------------------------
    // Card
    // --------------------------------------------------------

    if (selected) {
        display.fillRoundRect(
            left,
            y,
            cardWidth,
            cardHeight,
            5,
            SSD1306_WHITE
        );

        display.drawRoundRect(
            left,
            y,
            cardWidth,
            cardHeight,
            5,
            SSD1306_BLACK
        );
    } else {
        display.drawRoundRect(
            left,
            y,
            cardWidth,
            cardHeight,
            5,
            SSD1306_WHITE
        );
    }

    // --------------------------------------------------------
    // Logo
    // --------------------------------------------------------

    int logoX = centerX - 12;
    int logoY = y + 4;

    if (selected) {

        display.drawBitmap(
            logoX,
            logoY,
            gameLogos[gameIndex],
            24,
            24,
            SSD1306_BLACK
        );

    } else {

        display.drawBitmap(
            logoX,
            logoY,
            gameLogos[gameIndex],
            24,
            24,
            SSD1306_WHITE
        );
    }

    // --------------------------------------------------------
    // Name
    // --------------------------------------------------------

    display.setTextSize(1);

    int nameWidth = strlen(gameNames[gameIndex]) * 6;

    int nameX = centerX - nameWidth / 2;

    display.setCursor(nameX, y + 30);

    if (selected) {
        display.setTextColor(SSD1306_BLACK);
    } else {
        display.setTextColor(SSD1306_WHITE);
    }

    display.print(gameNames[gameIndex]);

    display.setTextColor(SSD1306_WHITE);
}

// ============================================================
// DRAW LAUNCHER
// ============================================================

static void drawGameLauncher() {

    display.clearDisplay();

    // --------------------------------------------------------
    // Header
    // --------------------------------------------------------

    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(0, 0);
    display.print("GAMES");

    display.setCursor(99, 0);
    display.print("HOME");

    display.drawLine(
        0,
        9,
        127,
        9,
        SSD1306_WHITE
    );

    // --------------------------------------------------------
    // Animation
    // --------------------------------------------------------

    if (animationOffset > 0) {

        if (millis() - lastAnimationTime >= 15) {

            animationOffset -= 2;

            if (animationOffset < 0) {
                animationOffset = 0;
            }

            lastAnimationTime = millis();
        }
    }

    // --------------------------------------------------------
    // Three-card carousel
    // --------------------------------------------------------

    int leftIndex =
        (selectedGame - 1 + GAME_COUNT) % GAME_COUNT;

    int rightIndex =
        (selectedGame + 1) % GAME_COUNT;

    int offset = animationOffset;

    drawGameCard(
        leftIndex,
        36 - offset * animationDirection,
        16,
        false
    );

    drawGameCard(
        selectedGame,
        64,
        16,
        true
    );

    drawGameCard(
        rightIndex,
        92 + offset * animationDirection,
        16,
        false
    );

    // --------------------------------------------------------
    // Bottom controls
    // --------------------------------------------------------

    display.setCursor(4, 59);

    display.print("4/6");

    display.setCursor(30, 59);
    display.print("MOVE");

    display.setCursor(74, 59);
    display.print("SEL");

    display.display();
}

// ============================================================
// MAIN GAMES HANDLER
// ============================================================

void handleGames() {

    if (!launcherInitialized) {

        pinMode(SELECT_PIN, INPUT_PULLUP);
        pinMode(BACK_PIN, INPUT_PULLUP);

        launcherInitialized = true;
        selectedGame = 0;
        animationOffset = 0;
        gameAppState = GAME_STATE_LAUNCHER;

        loadGameScores();
    }

    // Read input exactly once per frame and hand it down to
    // whichever state needs it. Previously this was read once
    // here AND again inside each game's own handle*() function,
    // which meant a single physical press could be consumed by
    // the first getKey() call and never seen by the second --
    // that's what broke Flappy (all-getKey()-driven) and quietly
    // ate restart/keypad input in Snake and Pong too.
    char key = getKey();

    if (gameAppState == GAME_STATE_PLAYING) {

        // Global back-to-launcher check, handled HERE rather than
        // inside the individual game. This is what makes '*' / B2
        // reliably return to the selector -- it doesn't depend on
        // snake/pong/flappy knowing the launcher's state machine
        // exists. If a game needs '*' for its own controls, give
        // it a different key and keep this one reserved for exit.
        if (key == '*') {
            gameAppState = GAME_STATE_LAUNCHER;
            animationOffset = 0;
            return;
        }

        gameHandlers[selectedGame](key);
        return;
    }

    handleGameLauncherInput(key);
    drawGameLauncher();
}
