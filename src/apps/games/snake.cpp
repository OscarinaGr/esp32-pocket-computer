#include "snake.h"

#include "../../core/navigation.h"

#include "../../hardware/keypad.h"
#include "../../hardware/display.h"
#include "../../hardware/joystick.h"

#include "games.h"
#include "game_scores.h"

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

    updateHighScore(GAME_SNAKE, snakeScore);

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

      updateHighScore(GAME_SNAKE, snakeScore);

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


// CHANGED: takes the key already read once this frame by
// handleGames() instead of calling getKey() itself -- avoids
// the double-read-per-frame bug (see games.cpp).
void handleSnake(char key) {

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
