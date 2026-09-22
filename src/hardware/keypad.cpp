#include "keypad.h"
#include <Arduino.h>

// ============================================================
// KEYPAD
// ============================================================

const byte ROWS = 4;
const byte COLS = 4;

char keys[ROWS][COLS] = {
  {'D', 'C', 'B', 'A'},
  {'#', '9', '6', '3'},
  {'0', '8', '5', '2'},
  {'*', '7', '4', '1'}
};

byte rowPins[ROWS] = {
  32, 33, 25, 26
};

byte colPins[COLS] = {
  27, 14, 12, 13
};

Keypad keypad = Keypad(
  makeKeymap(keys),
  rowPins,
  colPins,
  ROWS,
  COLS
);


// Returns the "effective" key: whatever's on the keypad matrix,
// or B1/B2 translated to the same 'D' (select) / '*' (back)
// that the rest of the code already understands. This is what
// makes B1 = select and B2 = back "by default" everywhere,
// without having to touch every single screen's logic.
char getKey() {

  char k = keypad.getKey();

  if (k) return k;

  if (buttonPressed(BUTTON_1)) return 'D';
  if (buttonPressed(BUTTON_2)) return '*';

  return 0;
}