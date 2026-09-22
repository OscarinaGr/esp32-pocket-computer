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

String textBuffer = "";

int textCursor = 0;


// ============================================================
// T9 / NOKIA MULTI-TAP INPUT
// ============================================================

// Each key cycles through its letters, then its own digit,
// then wraps. '0' cycles space then 0. '1' cycles punctuation.
const char* t9Map[10] = {

  " 0",         // 0
  "qwe1",    // 1
  "rty2",       // 2
  "uiop3",       // 3
  "asd4",       // 4
  "fgh5",       // 5
  "jkl;\":'6",       // 6
  "zxc7",      // 7
  "vbn8",       // 8
  "m,.?<>/9"       // 9

};

char lastT9Key = 0;

int t9Index = 0;

unsigned long lastT9Time = 0;

const unsigned long T9_TIMEOUT = 900;

const int T9_TEXT_X = 2;
const int T9_TEXT_Y = 22;

// From x=2 to the right edge of the 128px display.
const int T9_TEXT_WIDTH = SCREEN_WIDTH - T9_TEXT_X;


int t9ScrollOffset = 0;


// ============================================================
// CALCULATOR
// ============================================================

String calcInput = "";
String calcResult = "";


// ============================================================
// SNAKE
// ============================================================

#define SNAKE_MAX 64

int snakeX[SNAKE_MAX];
int snakeY[SNAKE_MAX];

int snakeLength;

int foodX;
int foodY;

int snakeDX;
int snakeDY;

bool snakeGameOver = false;

unsigned long lastSnakeMove = 0;

int snakeScore = 0;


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


void handleSnake();
void handlePong();
void handleFlappy();

void createDirectories();

void resetSnake();
void spawnFood();
void moveSnake();
void drawSnake();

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
// CALCULATOR
// ============================================================

void handleCalculator() {

  display.clearDisplay();

  drawHeader("CALCULATOR");


  display.setCursor(
    0,
    17
  );

  display.println(
    calcInput
  );

  display.setCursor(
    0,
    27
  );

  display.println(
    calcResult
  );


  display.setCursor(
    0,
    40
  );

  display.println(
    "0-9 number"
  );

  display.println(
    "A +   B -"
  );

  display.println(
    "C clear  1 ="
  );


  display.display();


  char key =
    getKey();


  if (
    key >= '0' &&
    key <= '9'
  ) {

    calcInput += key;
  }


  if (key == 'A') {

    calcInput += "+";
  }


  if (key == 'B') {

    calcInput += "-";
  }


  if (key == 'C') {

    calcInput = "";

    calcResult = "";
  }


  if (key == 'D') {

    calculateExpression();
  }


  if (key == '*') {

    calcInput = "";

    calcResult = "";

    returnHome();
  }
}


// ============================================================
// BASIC CALCULATOR
// ============================================================

void calculateExpression() {

  int plus =
    calcInput.indexOf('+');

  int minus =
    calcInput.indexOf('-');


  int op = -1;

  char operation = 0;


  if (plus >= 0) {

    op = plus;

    operation = '+';
  }


  if (
    minus >= 0 &&
    (op < 0 || minus < op)
  ) {

    op = minus;

    operation = '-';
  }


  if (op < 0) {

    calcResult =
      calcInput;

    return;
  }


  float a =
    calcInput.substring(
      0,
      op
    ).toFloat();

  float b =
    calcInput.substring(
      op + 1
    ).toFloat();


  float result = 0;


  if (operation == '+')
    result = a + b;

  if (operation == '-')
    result = a - b;


  calcResult =
    String(result, 2);
}


// ============================================================
// SNAKE (joystick-controlled)
// ============================================================

void resetSnake() {

  snakeLength = 3;

  snakeDX = 1;
  snakeDY = 0;

  snakeGameOver = false;

  snakeScore = 0;


  for (
    int i = 0;
    i < snakeLength;
    i++
  ) {

    // Must stay a multiple of 4: the snake moves in steps of 4
    // and food always spawns on a multiple of 4, so a
    // misaligned start (e.g. 50) means the head can never land
    // exactly on the food -- it'll pass right through it.
    snakeX[i] =
      48 - i * 4;

    snakeY[i] =
      32;
  }


  spawnFood();
}


void spawnFood() {

  foodX =
    random(
      3,
      31
    ) * 4;

  foodY =
    random(
      4,
      15
    ) * 4;
}


void moveSnake() {

  if (snakeGameOver)
    return;


  for (
    int i = snakeLength - 1;
    i > 0;
    i--
  ) {

    snakeX[i] =
      snakeX[i - 1];

    snakeY[i] =
      snakeY[i - 1];
  }


  snakeX[0] +=
    snakeDX * 4;

  snakeY[0] +=
    snakeDY * 4;


  // Screen boundaries.
  // Top bound nudged to 10 so the snake never visually
  // touches/overlaps the header divider line.

  if (
    snakeX[0] < 0 ||
    snakeX[0] >= 128 ||
    snakeY[0] < 10 ||
    snakeY[0] >= 64
  ) {

    snakeGameOver = true;

    return;
  }


  // Self collision

  for (
    int i = 1;
    i < snakeLength;
    i++
  ) {

    if (
      snakeX[0] ==
      snakeX[i] &&

      snakeY[0] ==
      snakeY[i]
    ) {

      snakeGameOver = true;

      return;
    }
  }


  // Food

  if (
    snakeX[0] == foodX &&
    snakeY[0] == foodY
  ) {

    if (
      snakeLength <
      SNAKE_MAX
    ) {

      snakeLength++;
    }

    snakeScore++;

    spawnFood();
  }
}


void drawSnake() {

  display.clearDisplay();

  drawHeader(
    "SNAKE"
  );


  for (
    int i = 0;
    i < snakeLength;
    i++
  ) {

    display.fillRect(
      snakeX[i],
      snakeY[i],
      4,
      4,
      SSD1306_WHITE
    );
  }


  display.fillRect(
    foodX,
    foodY,
    4,
    4,
    SSD1306_WHITE
  );


  display.setCursor(
    100,
    0
  );

  display.print(
    snakeScore
  );


  if (snakeGameOver) {

    display.fillRect(
      20,
      24,
      88,
      20,
      SSD1306_BLACK
    );

    display.drawRect(
      20,
      24,
      88,
      20,
      SSD1306_WHITE
    );

    display.setCursor(
      32,
      30
    );

    display.print(
      "GAME OVER"
    );

    display.setCursor(
      26,
      38
    );

    display.print(
      "1 = restart"
    );
  }


  display.display();
}


void handleSnake() {

  char key = getKey();


  if (snakeGameOver) {

    drawSnake();

    if (key == 'D') {

      resetSnake();
    }

    if (key == '*') {

      returnHome();
    }

    return;
  }


  // ----------------------------------------------------------
  // JOYSTICK CONTROLS
  // ----------------------------------------------------------

  JoyDir d = readJoystickDirection();

  if (d.up && snakeDY != 1) {
    snakeDX = 0;
    snakeDY = -1;
  }

  if (d.down && snakeDY != -1) {
    snakeDX = 0;
    snakeDY = 1;
  }

  if (d.left && snakeDX != 1) {
    snakeDX = -1;
    snakeDY = 0;
  }

  if (d.right && snakeDX != -1) {
    snakeDX = 1;
    snakeDY = 0;
  }


  if (key == '*') {

    returnHome();

    return;
  }


  if (
    millis() -
    lastSnakeMove >
    120
  ) {

    moveSnake();

    lastSnakeMove =
      millis();
  }


  drawSnake();
}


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


