#include <SD.h>
#include "../config.h"
#include "display.h"
#include "sd_card.h"

SPIClass sdSPI(VSPI);

void initSD() {
  sdSPI.begin(
    SD_SCK,
    SD_MISO,
    SD_MOSI,
    SD_CS
  );

  if (!SD.begin(SD_CS, sdSPI)) {

    Serial.println("SD FAILED");

    showMessage(
      "SD ERROR",
      "Check card",
      1000
    );

  } else {

    Serial.println("SD OK");

    Serial.printf(
        "MUSIC ROOT: %s\n",
        SD.exists("/music") ? "FOUND" : "NOT FOUND"
    );

    File music = SD.open("/music");

    if (music) {
        Serial.printf(
            "OPEN /music: %s\n",
            music.isDirectory() ? "DIRECTORY" : "NOT DIRECTORY"
        );
        music.close();
    } else {
        Serial.println("OPEN /music: FAILED");
    }

    createDirectories();
  }
}


void initSDMinimal() {

    sdSPI.begin(
        SD_SCK,
        SD_MISO,
        SD_MOSI,
        SD_CS
    );

    if (!SD.begin(SD_CS, sdSPI)) {

        Serial.println("SD FAILED");

        showMessage(
            "SD ERROR",
            "Check card",
            1000
        );

        return;
    }

    Serial.println("SD OK");
}


// ============================================================
// DIRECTORY CREATION
// ============================================================

void createDirectories() {

  if (!SD.exists("/notes"))
    SD.mkdir("/notes");

  if (!SD.exists("/games"))
    SD.mkdir("/games");

  if (!SD.exists("/wiki"))
    SD.mkdir("/wiki");
  
  if(!SD.exists("/music"))
    SD.mkdir("/music");

  if (!SD.exists("/config"))
    SD.mkdir("/config");

  if (!SD.exists("/schedule.txt")) {

    File f =
      SD.open(
        "/schedule.txt",
        FILE_WRITE
      );

    if (f) {

      f.println(
        "No schedule configured."
      );

      f.println(
        "Edit schedule.txt on SD."
      );

      f.close();
    }
  }


  if (!SD.exists("/notes.txt")) {

    File f =
      SD.open(
        "/notes.txt",
        FILE_WRITE
      );

    if (f) {

      f.println(
        "ESP32 Pocket Computer"
      );

      f.println(
        "Notes:"
      );

      f.close();
    }
  }
}

bool isSDReady() {
  return SD.cardType() != CARD_NONE;
}

uint8_t getSDCardType() {
  return SD.cardType();
}

uint64_t getSDCardSize() {
  return SD.cardSize();
}


// ============================================================
// FILE EXISTS
// ============================================================

bool sdFileExists(const char* path) {
    return SD.exists(path);
}


// ============================================================
// READ TEXT FILE
// ============================================================

bool sdReadText(const char* path, String& output) {

    File file = SD.open(path);

    if (!file)
        return false;

    output = file.readString();

    file.close();

    return true;
}

bool sdWriteText(const char* path, const String& text) {

    if (!isSDReady()) {
        return false;
    }

    // Remove the old file so we completely replace its contents.
    if (SD.exists(path)) {
        SD.remove(path);
    }

    File file = SD.open(path, FILE_WRITE);

    if (!file) {
        return false;
    }

    size_t written = file.print(text);

    file.close();

    return written == text.length();
}


// ============================================================
// APPEND LINE
// ============================================================

bool sdAppendLine(const char* path, const String& text) {

    File file = SD.open(path, FILE_APPEND);

    if (!file)
        return false;

    file.println(text);

    file.close();

    return true;
}

// ============================================================
// LIST DIRECTORY
// ============================================================

bool sdListDirectory(
    const char* path,
    String* names,
    bool* isDirectory,
    int maxEntries,
    int& count
) {

    count = 0;

    File root = SD.open(path);

    if (!root)
        return false;

    if (!root.isDirectory()) {

        root.close();

        return false;
    }


    File entry =
        root.openNextFile();


    while (
        entry &&
        count < maxEntries
    ) {

        String name =
            entry.name();


        // Remove path prefix.
        int slash =
            name.lastIndexOf('/');

        if (slash >= 0)
            name =
                name.substring(
                    slash + 1
                );


        names[count] =
            name;

        isDirectory[count] =
            entry.isDirectory();

        count++;


        entry.close();

        entry =
            root.openNextFile();
    }


    root.close();

    return true;
}

File sdOpenFile(const char* path) {

    if (!isSDReady()) {
        Serial.println("SD: card not ready");
        return File();
    }

    File file = SD.open(path, FILE_READ);

    if (!file) {
        Serial.print("SD: failed to open ");
        Serial.println(path);
    }

    return file;
}