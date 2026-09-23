#include "flappy.h"

#include "../../core/navigation.h"
#include "../../hardware/keypad.h"
#include "../../hardware/joystick.h"
#include "../../hardware/display.h"

#include "games.h"
#include "game_scores.h"

#include <Arduino.h>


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

    bool newHighScore = updateHighScore(GAME_FLAPPY, flapScore);
  }

  if (flapY < 10 || flapY > 60) {
    flapGameOver = true;

    bool newHighScore = updateHighScore(GAME_FLAPPY, flapScore);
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


// CHANGED: takes the key already read once this frame by
// handleGames() instead of calling getKey() itself -- avoids
// the double-read-per-frame bug (see games.cpp). This is the
// fix that matters most here, since Flappy's entire control
// scheme lives on getKey().
void handleFlappy(char key) {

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
