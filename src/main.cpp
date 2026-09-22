#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <Keypad.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <SPI.h>
#include <SD.h>

#include "core/app_state.h"
#include "hardware/hardware.h"
#include "config.h"


// ============================================================
// GENERAL UI
// ============================================================

unsigned long lastScreenUpdate = 0;


// ============================================================
// TEXT INPUT
// ============================================================


int textCursor = 0;





// ============================================================
// PONG
// ============================================================

int pongBallX, pongBallY;
int pongBallDX, pongBallDY;
int pongPaddleY;
int pongScore;
bool pongGameOver;

unsigned long lastPongMove = 0;


// ============================================================
// FLAPPY
// ============================================================

int flapY;
int flapVel;
int pipeX;
int pipeGapY;
int flapScore;
bool flapGameOver;

unsigned long lastFlapMove = 0;


// ============================================================
// FUNCTION DECLARATIONS
// ============================================================


void handlePong();
void handleFlappy();

void createDirectories();

void resetPong();
void movePongBall();
void drawPong();

void resetFlappy();
void moveFlappy();
void drawFlappy();

void scanI2C();
void calculateExpression();


String sanitizeFilename(String text);
String readWikiField(File &f, String field);

int countWrappedLines(String text);
String getWrappedLine(String text, int targetLine);

void resetWikiReader();


// ============================================================
// SETUP
// ============================================================

void setup() {

  Serial.begin(115200);

  delay(500);

  Serial.println();
  Serial.println("==============================");
  Serial.println(" ESP32 POCKET COMPUTER");
  Serial.println(" Prototype v2");
  Serial.println("==============================");

  initHardware();


  // ----------------------------------------------------------
  // BUTTONS
  // ----------------------------------------------------------

  pinMode(BUTTON_1, INPUT_PULLUP);
  pinMode(BUTTON_2, INPUT_PULLUP);


  // ----------------------------------------------------------
  // JOYSTICK
  // ----------------------------------------------------------

  analogReadResolution(12);


  // ----------------------------------------------------------
  // I2C
  // ----------------------------------------------------------

  







  // ----------------------------------------------------------
  // WIFI
  // ----------------------------------------------------------

  WiFi.mode(WIFI_STA);

  WiFi.disconnect(true);

  delay(100);


  // ----------------------------------------------------------
  // DONE
  // ----------------------------------------------------------

  currentApp = APP_HOME;

  menuIndex = 0;
  homePageIndex = 0;

  display.clearDisplay();
  display.display();
}


// ============================================================
// LOOP
// ============================================================

void loop() {

  switch (currentApp) {

    case APP_HOME:
      handleHome();
      break;

    case APP_CALENDAR:
      handleCalendar();
      break;

    case APP_NOTES:
      handleNotes();
      break;

    case APP_FILES:
      handleFiles();
      break;

    case APP_FILE_VIEWER:
      handleFileViewer();
      break;

    case APP_WIFI:
      handleWiFi();
      break;

    case APP_SYSTEM:
      handleSystem();
      break;

    case APP_DIAGNOSTICS:
      handleDiagnostics();
      break;

    case APP_CALCULATOR:
      handleCalculator();
      break;

    case APP_SNAKE:
      handleSnake();
      break;

    case APP_PONG:
      handlePong();
      break;

    case APP_FLAPPY:
      handleFlappy();
      break;

    case APP_WIKIREADER:
      handleWikiReader();
      break;

    case APP_CLOCK_SETTINGS:
      handleClockSettings();
      break;
  }

  delay(5);
}


// ============================================================
// INPUT HELPERS
// ============================================================

















// ============================================================
// PONG (joystick paddle, single player vs wall)
// ============================================================

void resetPong() {

  pongBallX = 64;
  pongBallY = 30;

  pongBallDX = 2;
  pongBallDY = 2;

  pongPaddleY = 24;

  pongScore = 0;

  pongGameOver = false;
}


void movePongBall() {

  if (pongGameOver) return;

  pongBallX += pongBallDX;
  pongBallY += pongBallDY;

  if (pongBallY <= 10 || pongBallY >= 61) {
    pongBallDY = -pongBallDY;
  }

  if (pongBallX <= 0) {
    pongBallDX = -pongBallDX;
  }

  if (pongBallX >= 119) {

    if (
      pongBallY >= pongPaddleY &&
      pongBallY <= pongPaddleY + 16
    ) {

      pongBallDX = -pongBallDX;

      pongScore++;

    } else if (pongBallX >= 128) {

      pongGameOver = true;
    }
  }
}


void drawPong() {

  display.clearDisplay();

  drawHeader("PONG");

  display.fillRect(122, pongPaddleY, 4, 16, SSD1306_WHITE);

  display.fillRect(pongBallX, pongBallY, 3, 3, SSD1306_WHITE);

  display.setCursor(100, 0);
  display.print(pongScore);

  if (pongGameOver) {

    display.fillRect(20, 24, 88, 20, SSD1306_BLACK);
    display.drawRect(20, 24, 88, 20, SSD1306_WHITE);

    display.setCursor(32, 30);
    display.print("GAME OVER");

    display.setCursor(26, 38);
    display.print("1 = restart");
  }

  display.display();
}


void handlePong() {

  char key = getKey();

  if (pongGameOver) {

    drawPong();

    if (key == 'D') resetPong();
    if (key == '*') returnHome();

    return;
  }


  // Direct positional control -- more responsive than the
  // debounced menu joyVertical(), which suits a paddle better.
  int raw = analogRead(JOY_Y_PIN);

  if (JOY_INVERT_Y) raw = 4095 - raw;

  pongPaddleY = map(raw, 0, 4095, 10, 64 - 16);

  if (pongPaddleY < 10) pongPaddleY = 10;
  if (pongPaddleY > 48) pongPaddleY = 48;


  if (key == '*') {

    returnHome();

    return;
  }


  if (millis() - lastPongMove > 40) {

    movePongBall();

    lastPongMove = millis();
  }


  drawPong();
}


// ============================================================
// FLAPPY (button-controlled)
// ============================================================

void resetFlappy() {

  flapY = 30;
  flapVel = 0;

  pipeX = 128;
  pipeGapY = random(15, 40);

  flapScore = 0;

  flapGameOver = false;
}


void moveFlappy() {

  if (flapGameOver) return;

  flapVel += 1;

  if (flapVel > 4) flapVel = 4;

  flapY += flapVel;

  pipeX -= 3;

  if (pipeX < -6) {

    pipeX = 128;

    pipeGapY = random(15, 40);

    flapScore++;
  }

  bool inPipeX = (pipeX < 20 && pipeX > 6);
  bool inGap =
    (flapY > pipeGapY && flapY + 4 < pipeGapY + 18);

  if (inPipeX && !inGap) {
    flapGameOver = true;
  }

  if (flapY < 10 || flapY > 60) {
    flapGameOver = true;
  }
}


void drawFlappy() {

  display.clearDisplay();

  drawHeader("FLAPPY");

  display.fillRect(12, flapY, 4, 4, SSD1306_WHITE);

  display.fillRect(pipeX, 10, 4, pipeGapY - 10, SSD1306_WHITE);
  display.fillRect(
    pipeX,
    pipeGapY + 18,
    4,
    64 - (pipeGapY + 18),
    SSD1306_WHITE
  );

  display.setCursor(100, 0);
  display.print(flapScore);

  if (flapGameOver) {

    display.fillRect(20, 24, 88, 20, SSD1306_BLACK);
    display.drawRect(20, 24, 88, 20, SSD1306_WHITE);

    display.setCursor(32, 30);
    display.print("GAME OVER");

    display.setCursor(26, 38);
    display.print("1 = restart");
  }

  display.display();
}


void handleFlappy() {

  char key = getKey();

  if (flapGameOver) {

    drawFlappy();

    if (key == 'D') resetFlappy();
    if (key == '*') returnHome();

    return;
  }


  if (key == 'D') {

    flapVel = -4;   // flap
  }

  if (key == '*') {

    returnHome();

    return;
  }


  if (millis() - lastFlapMove > 60) {

    moveFlappy();

    lastFlapMove = millis();
  }


  drawFlappy();
}


