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

    createDirectories();
  }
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