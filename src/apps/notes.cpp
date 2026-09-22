#include "notes.h"

#include "../hardware/display.h"


// ============================================================
// NOTES
// ============================================================

void handleNotes() {

  static bool editing = false;

  static String noteText = "";
  static bool capsOn = false;

  if (!editing) {

    display.clearDisplay();

    drawHeader("NOTES");

    display.setCursor(2, 18);
    display.println("1 = new note");

    display.setCursor(2, 30);
    display.println("A = view note");

    display.setCursor(2, 42);
    display.println("2 = back");

    display.display();


    char key = getKey();

    if (key == 'D') {

      editing = true;

      noteText = "";
      capsOn = false;

      textBuffer = "";
      t9ScrollOffset = 0;
      lastT9Key = 0;
      t9Index = 0;
      lastT9Time = 0;
    }

    if (key == 'A') {

      if (SD.exists("/notes.txt")) {

        openedFile = "/notes.txt";

        currentApp = APP_FILE_VIEWER;
      }

    }

    if (key == '*') {

      returnHome();
    }

    return;
  }


  // ----------------------------------------------------------
  // EDITING (Nokia-style T9)
  // ----------------------------------------------------------

  drawT9Input(
    "NEW NOTE",
    noteText,
    capsOn
  );


  char key = keypad.getKey();

  if (!key) {

    if (buttonPressed(BUTTON_1)) key = 'D';
    else if (buttonPressed(BUTTON_2)) key = '*';
  }


  if (key == '*') {

    editing = false;

    return;
  }


  if (key == 'D') {

    File f =
      SD.open(
        "/notes.txt",
        FILE_APPEND
      );

    if (f) {

      f.println(
        noteText
      );

      f.close();

      showMessage(
        "NOTE SAVED",
        ""
      );

    } else {

      showMessage(
        "SD WRITE ERROR",
        ""
      );
    }

    editing = false;

    return;
  }


  if (key == '#') {

    capsOn = !capsOn;

    return;
  }


  if (key == 'C') {

    if (noteText.length() > 0) {
      noteText.remove(noteText.length() - 1);
    }

    return;
  }


  if (
    key >= '0' &&
    key <= '9'
  ) {

    t9Process(
      key,
      noteText,
      capsOn
    );
  }
}