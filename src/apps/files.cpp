#include "files.h"

#include "../hardware/sd_card.h"
#include <SD.h>

#include "../hardware/display.h"
#include "../hardware/joystick.h"
#include "../hardware/keypad.h"

#include "../core/navigation.h"
#include "../core/app_state.h"

// ============================================================
// FILE BROWSER
// ============================================================

String currentDirectory = "/";

String fileNames[20];
bool fileIsDirectory[20];

int fileCount = 0;
int fileIndex = 0;

String openedFile = "";



// ============================================================
// FILE SCANNER
// ============================================================

void scanFiles(String path) {

  fileCount = 0;

  File root =
    SD.open(path);

  if (!root)
    return;

  if (!root.isDirectory()) {

    root.close();

    return;
  }


  File entry =
    root.openNextFile();


  while (
    entry &&
    fileCount < 20
  ) {

    String name =
      entry.name();

    // Remove path prefix for display.
    int slash =
      name.lastIndexOf('/');

    if (slash >= 0)
      name =
        name.substring(
          slash + 1
        );

    fileNames[fileCount] =
      name;

    fileIsDirectory[fileCount] =
      entry.isDirectory();

    fileCount++;

    entry.close();

    entry =
      root.openNextFile();
  }

  root.close();
}


// ============================================================
// FILE VIEWER
// ============================================================

void handleFileViewer() {

  display.clearDisplay();

  drawHeader(
    openedFile.c_str()
  );


  if (!SD.exists(openedFile)) {

    display.setCursor(
      2,
      20
    );

    display.println(
      "File not found"
    );

    display.display();

    if (getKey() == '*')
      currentApp = APP_FILES;

    return;
  }


  File f =
    SD.open(openedFile);


  if (!f) {

    display.setCursor(
      2,
      20
    );

    display.println(
      "Cannot open"
    );

    display.display();

    if (getKey() == '*')
      currentApp = APP_FILES;

    return;
  }


  int y = 16;

  while (
    f.available() &&
    y < 54
  ) {

    String line =
      f.readStringUntil('\n');

    line.trim();

    if (line.length() > 20)
      line =
        line.substring(
          0,
          20
        );

    display.setCursor(
      0,
      y
    );

    display.print(
      line
    );

    y += 9;
  }

  f.close();


  display.display();


  char key = getKey();

  if (key == '*') {

    currentApp =
      APP_FILES;
  }
}


// ============================================================
// FILES
// ============================================================

void handleFiles() {

  static bool loaded = false;

  if (!loaded) {

    scanFiles(
      currentDirectory
    );

    loaded = true;
  }


  display.clearDisplay();

  drawHeader(
    currentDirectory.c_str()
  );


  if (fileCount == 0) {

    display.setCursor(2, 25);

    display.println(
      "Directory empty"
    );

  } else {

    int start =
      (fileIndex / 4) * 4;

    for (int i = 0; i < 4; i++) {

      int index = start + i;

      if (index >= fileCount)
        break;

      int y = 17 + i * 10;

      if (index == fileIndex) {

        display.fillRect(
          0,
          y - 1,
          128,
          9,
          SSD1306_WHITE
        );

        display.setTextColor(
          SSD1306_BLACK
        );
      }

      display.setCursor(
        2,
        y
      );

      display.print(
        index == fileIndex
          ? "> "
          : "  "
      );

      display.print(
        fileIsDirectory[index]
          ? "[D] "
          : "[F] "
      );

      String name =
        fileNames[index];

      if (name.length() > 15)
        name =
          name.substring(0, 15);

      display.print(
        name
      );

      display.setTextColor(
        SSD1306_WHITE
      );
    }
  }


  display.setCursor(
    2,
    56
  );

  display.print(
    "U/D nav 1 open 2 back"
  );

  display.display();


  int vy = joyVertical();

  if (vy < 0 && fileCount > 0) {

    fileIndex--;

    if (fileIndex < 0)
      fileIndex = fileCount - 1;
  }

  if (vy > 0 && fileCount > 0) {

    fileIndex++;

    if (fileIndex >= fileCount)
      fileIndex = 0;
  }


  char key = getKey();

  if (key == '*') {

    returnHome();

    loaded = false;

    return;
  }


  if (key == 'D') {

    if (fileCount == 0)
      return;

    String selected =
      currentDirectory;

    if (
      !selected.endsWith("/")
    )
      selected += "/";

    selected +=
      fileNames[fileIndex];


    if (fileIsDirectory[fileIndex]) {

      currentDirectory =
        selected;

      fileIndex = 0;

      loaded = false;

    } else {

      openedFile =
        selected;

      currentApp =
        APP_FILE_VIEWER;

      loaded = false;
    }
  }
}