#include "pong.h"

#include <Arduino.h>

#include "../../core/navigation.h"

#include "../../hardware/display.h"
#include "../../hardware/keypad.h"
#include "../../hardware/joystick.h"

#include "games.h"
#include "game_scores.h"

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

      updateHighScore(GAME_PONG, pongScore);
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


// CHANGED: takes the key already read once this frame by
// handleGames() instead of calling getKey() itself -- avoids
// the double-read-per-frame bug (see games.cpp).
void handlePong(char key) {

  if (pongGameOver) {

    drawPong();

    if (key == 'D') resetPong();
    if (key == '*') returnHome();

    return;
  }


  pongPaddleY = joystickYPosition(10, 48);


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
