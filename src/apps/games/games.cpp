#include "games.h"

#include "games.h"

#include <Arduino.h>

#include "../../hardware/display.h"
#include "../../hardware/joystick.h"
#include "../../hardware/keypad.h"

#include "../../core/navigation.h"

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
    0x00, 0x3C, 0x00,
    0x00, 0x42, 0x00,
    0x00, 0x81, 0x00,
    0x01, 0x81, 0x80,
    0x03, 0x00, 0xC0,
    0x06, 0x00, 0x60,
    0x0C, 0x00, 0x30,
    0x18, 0x00, 0x18,
    0x30, 0x00, 0x0C,
    0x60, 0x00, 0x06,
    0x40, 0x00, 0x02,
    0x40, 0x00, 0x02,
    0x60, 0x00, 0x06,
    0x30, 0x00, 0x0C,
    0x18, 0x00, 0x18,
    0x0C, 0x00, 0x30,
    0x06, 0x00, 0x60,
    0x03, 0x00, 0xC0,
    0x01, 0x81, 0x80,
    0x00, 0x81, 0x00,
    0x00, 0x42, 0x00,
    0x00, 0x3C, 0x00,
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
    0x00, 0x18, 0x00,
    0x00, 0x18, 0x00,
    0x00, 0x18, 0x00,
    0x00, 0x18, 0x00,
    0x00, 0x18, 0x00,
    0x00, 0x18, 0x00,
    0x00, 0x18, 0x00,
    0x00, 0x18, 0x00,
    0x00, 0x18, 0x00,
    0x00, 0x18, 0x00,
    0x00, 0x00, 0x00,
    0x80, 0x00, 0x01,
    0x80, 0x00, 0x01,
    0x80, 0x00, 0x01,
    0x80, 0x00, 0x01,
    0x80, 0x00, 0x01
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
    0x0F, 0xFF, 0xF0,
    0x1F, 0xFF, 0xF8,
    0x3F, 0xFF, 0xFC,
    0x7F, 0xFF, 0xFE,
    0x7F, 0xFF, 0xFE,
    0x3F, 0xFF, 0xFC,
    0x1F, 0xFF, 0xF8,
    0x0F, 0xFF, 0xF0,
    0x07, 0xFF, 0xE0,
    0x03, 0xFF, 0xC0,
    0x01, 0xFF, 0x80,
    0x00, 0xFF, 0x00,
    0x00, 0x7E, 0x00,
    0x00, 0x3C, 0x00,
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

// ============================================================
// LAUNCHER STATE
// ============================================================

static int selectedGame = 0;

static unsigned long lastInputTime = 0;
static unsigned long lastAnimationTime = 0;

static bool launcherInitialized = false;

static int animationOffset = 0;
static int animationDirection = 0;

// ============================================================
// INPUT
// ============================================================
static void handleGameLauncherInput() {

    char key = getKey();
    unsigned long now = millis();

    // Joystick
    int horizontal = joyHorizontal();

    if (horizontal < 0) {
        selectedGame--;

        if (selectedGame < 0)
            selectedGame = GAME_COUNT - 1;

        animationDirection = 1;
        animationOffset = 12;

        return;
    }

    if (horizontal > 0) {
        selectedGame++;

        if (selectedGame >= GAME_COUNT)
            selectedGame = 0;

        animationDirection = -1;
        animationOffset = 12;

        return;
    }

    // Keypad
    if (key == '4' || key == 'A') {
        selectedGame--;

        if (selectedGame < 0)
            selectedGame = GAME_COUNT - 1;

        animationDirection = 1;
        animationOffset = 12;

        return;
    }

    if (key == '6' || key == 'D') {
        selectedGame++;

        if (selectedGame >= GAME_COUNT)
            selectedGame = 0;

        animationDirection = -1;
        animationOffset = 12;

        return;
    }

    // Select
    if (key == '#') {
        // launch selected game
        return;
    }

    // Back
    if (key == '*') {
        // currentApp = APP_HOME;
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

    int spacing = 57;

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
    }

    handleGameLauncherInput();

    drawGameLauncher();
}