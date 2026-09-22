#include "t9.h"

#include "../hardware/display.h"
#include "../config.h"


String textBuffer = "";

namespace {

const char* t9Map[10] = {
    " 0",
    "qwe1",
    "rty2",
    "uiop3",
    "asd4",
    "fgh5",
    "jkl;\":'6",
    "zxc7",
    "vbn8",
    "m,.?<>/9"
};

char lastT9Key = 0;
int t9Index = 0;
unsigned long lastT9Time = 0;

constexpr unsigned long T9_TIMEOUT = 900;

constexpr int T9_TEXT_X = 2;
constexpr int T9_TEXT_Y = 22;
constexpr int T9_TEXT_WIDTH = SCREEN_WIDTH - T9_TEXT_X;

int t9ScrollOffset = 0;

}


// // ============================================================
// // T9 / NOKIA MULTI-TAP INPUT
// // ============================================================

// // Each key cycles through its letters, then its own digit,
// // then wraps. '0' cycles space then 0. '1' cycles punctuation.
// const char* t9Map[10] = {

//   " 0",         // 0
//   "qwe1",    // 1
//   "rty2",       // 2
//   "uiop3",       // 3
//   "asd4",       // 4
//   "fgh5",       // 5
//   "jkl;\":'6",       // 6
//   "zxc7",      // 7
//   "vbn8",       // 8
//   "m,.?<>/9"       // 9

// };

// char lastT9Key = 0;

// int t9Index = 0;

// unsigned long lastT9Time = 0;

// const unsigned long T9_TIMEOUT = 900;

// const int T9_TEXT_X = 2;
// const int T9_TEXT_Y = 22;

// // From x=2 to the right edge of the 128px display.
// const int T9_TEXT_WIDTH = SCREEN_WIDTH - T9_TEXT_X;


// int t9ScrollOffset = 0;

namespace {
  
  int getTextPixelWidth(const String& text) {
    int16_t x1, y1;
    uint16_t w, h;

    display.getTextBounds(
      text.c_str(),
      0,
      0,
      &x1,
      &y1,
      &w,
      &h
    );

    return w;
  }
  
  int getT9MaxScroll(const String &text) {

    int textWidth = getTextPixelWidth(text);

    return max(
      0,
      textWidth - T9_TEXT_WIDTH
    );
  }
}

// ============================================================
// T9 / NOKIA MULTI-TAP
// ============================================================

void t9Process(
  char key,
  String &target,
  bool capsOn
) {

  if (
    key < '0' ||
    key > '9'
  )
    return;


  int number =
    key - '0';


  const char* opts = t9Map[number];

  int len = strlen(opts);

  if (len == 0) {
    return;
  }


  unsigned long now =
    millis();


  if (
    lastT9Key == key &&
    now - lastT9Time <
    T9_TIMEOUT
  ) {

    t9Index++;

    if (t9Index >= len) {

      t9Index = 0;
    }


    if (target.length() > 0) {

      target.remove(
        target.length() - 1
      );
    }

  } else {

    t9Index = 0;
  }


  char c = opts[t9Index];

  if (capsOn && isAlpha(c)) {
    c = toupper(c);
  }

  target += c;


  lastT9Key = key;

  lastT9Time = now;
}


// ============================================================
// T9 INPUT DRAW
// ============================================================

void drawT9Input(
  const String &title,
  const String &text,
  bool capsOn
) {

  display.clearDisplay();

  drawHeader(
    title.substring(0, 20).c_str()
  );


  display.setCursor(0, 12);

  display.print(
    capsOn
      ? "[CAPS]"
      : "[abc]"
  );


  // ----------------------------------------------------------
  // Calculate valid scroll range
  // ----------------------------------------------------------

  int maxScroll =
    getT9MaxScroll(text);


  if (t9ScrollOffset > maxScroll)
    t9ScrollOffset = maxScroll;

  if (t9ScrollOffset < 0)
    t9ScrollOffset = 0;


  // ----------------------------------------------------------
  // Draw input WITHOUT wrapping
  // ----------------------------------------------------------

  display.setTextWrap(false);

  display.setCursor(
    T9_TEXT_X - t9ScrollOffset,
    T9_TEXT_Y
  );

  display.print(text);

  display.setTextWrap(true);


  // ----------------------------------------------------------
  // Separator
  // ----------------------------------------------------------

  display.drawLine(
    0,
    32,
    127,
    32,
    SSD1306_WHITE
  );


  // ----------------------------------------------------------
  // Keyboard hint
  // ----------------------------------------------------------

  display.setCursor(0, 36);
  display.print("1QWE 2RTY 3UIOP");

  display.setCursor(0, 45);
  display.print("4ASD 5FGH 6JKL");

  display.setCursor(0, 54);
  display.print("7ZXC 8VBN 9M,.?");


  display.display();
}



void resetT9() {
  textBuffer = "";

  lastT9Key = 0;
  t9Index = 0;
  lastT9Time = 0;
  t9ScrollOffset = 0;
}


// void handleT9HorizontalScroll(String &target) {

//   int x = analogRead(JOY_X_PIN);

//   if (JOY_INVERT_X)
//     x = 4095 - x;

//   if (
//     millis() - lastT9ScrollTime <
//     T9_SCROLL_REPEAT_MS
//   )
//     return;


//   bool moved = false;


//   // ----------------------------------------------------------
//   // LEFT
//   // ----------------------------------------------------------

//   if (
//     x <
//     JOY_CENTER - JOY_X_DEADZONE
//   ) {

//     t9ScrollOffset -= T9_SCROLL_STEP;

//     moved = true;
//   }


//   // ----------------------------------------------------------
//   // RIGHT
//   // ----------------------------------------------------------

//   else if (
//     x >
//     JOY_CENTER + JOY_X_DEADZONE
//   ) {

//     t9ScrollOffset += T9_SCROLL_STEP;

//     moved = true;
//   }


//   if (!moved)
//     return;


//   // ----------------------------------------------------------
//   // Clamp to the actual text width
//   // ----------------------------------------------------------

//   int maxScroll =
//     getT9MaxScroll(target);


//   t9ScrollOffset =
//     constrain(
//       t9ScrollOffset,
//       0,
//       maxScroll
//     );


//   lastT9ScrollTime =
//     millis();
// }


// T9Action handleT9Input(
//   String &target,
//   bool &capsOn
// ) {

//   // ----------------------------------------------------------
//   // HORIZONTAL SCROLL
//   // ----------------------------------------------------------

//   handleT9HorizontalScroll(target);


//   char key = getKey();

//   if (!key)
//     return T9_NONE;


//   // ----------------------------------------------------------
//   // CANCEL
//   // ----------------------------------------------------------

//   if (key == '*') {

//     return T9_CANCEL;
//   }


//   // ----------------------------------------------------------
//   // CONFIRM
//   // ----------------------------------------------------------

//   if (key == 'D') {

//     return T9_CONFIRM;
//   }


//   // ----------------------------------------------------------
//   // CAPS
//   // ----------------------------------------------------------

//   if (key == '#') {

//     capsOn = !capsOn;

//     return T9_CHANGED;
//   }


//   // ----------------------------------------------------------
//   // BACKSPACE
//   // ----------------------------------------------------------

//   if (key == 'C') {

//     if (target.length() > 0) {

//       target.remove(
//         target.length() - 1
//       );
//     }


//     // Recalculate after deletion.
//     int maxScroll =
//       getT9MaxScroll(target);


//     if (t9ScrollOffset > maxScroll)
//       t9ScrollOffset = maxScroll;


//     return T9_CHANGED;
//   }


//   // ----------------------------------------------------------
//   // T9 INPUT
//   // ----------------------------------------------------------

//   if (
//     key >= '0' &&
//     key <= '9'
//   ) {

//     t9Process(
//       key,
//       target,
//       capsOn
//     );


//     // --------------------------------------------------------
//     // Automatically reveal newest character.
//     // --------------------------------------------------------

//     t9ScrollOffset =
//       getT9MaxScroll(target);


//     return T9_CHANGED;
//   }


//   return T9_NONE;
// }
