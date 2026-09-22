#include "calculator.h"

#include "../hardware/display.h"
#include "../hardware/keypad.h"

#include "../core/navigation.h"


// ============================================================
// CALCULATOR
// ============================================================

String calcInput = "";
String calcResult = "";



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