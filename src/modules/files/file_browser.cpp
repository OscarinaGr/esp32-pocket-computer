#include "file_browser.h"

#include "../../hardware/display.h"
#include "../../hardware/joystick.h"
#include "../../hardware/keypad.h"
#include "../../hardware/sd_card.h"

#include "../../core/app_state.h"
#include "../../core/navigation.h"


// ============================================================
// FILE BROWSER STATE
// ============================================================

String currentDirectory = "/";

String fileNames[20];
bool fileIsDirectory[20];

int fileCount = 0;
int fileIndex = 0;


// ============================================================
// FILE SCANNER
// ============================================================

void scanFiles(String path) {

    sdListDirectory(
        path.c_str(),
        fileNames,
        fileIsDirectory,
        20,
        fileCount
    );
}


// ============================================================
// FILE BROWSER
// ============================================================

void handleFileBrowser() {

    static bool loaded = false;


    // --------------------------------------------------------
    // LOAD DIRECTORY
    // --------------------------------------------------------

    if (!loaded) {

        scanFiles(
            currentDirectory
        );

        loaded = true;
    }


    // --------------------------------------------------------
    // DRAW
    // --------------------------------------------------------

    display.clearDisplay();

    drawHeader(
        currentDirectory.c_str()
    );


    if (fileCount == 0) {

        display.setCursor(
            2,
            25
        );

        display.println(
            "Directory empty"
        );

    } else {

        int start =
            (fileIndex / 4) * 4;


        for (int i = 0; i < 4; i++) {

            int index =
                start + i;


            if (index >= fileCount)
                break;


            int y =
                17 + i * 10;


            // ------------------------------------------------
            // SELECTED ITEM
            // ------------------------------------------------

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


            // ------------------------------------------------
            // PREFIX
            // ------------------------------------------------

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


            // ------------------------------------------------
            // NAME
            // ------------------------------------------------

            String name =
                fileNames[index];


            if (name.length() > 15)
                name =
                    name.substring(
                        0,
                        15
                    );


            display.print(
                name
            );


            display.setTextColor(
                SSD1306_WHITE
            );
        }
    }


    // --------------------------------------------------------
    // FOOTER
    // --------------------------------------------------------

    display.setCursor(
        2,
        56
    );

    display.print(
        "U/D nav 1 open 2 back"
    );


    display.display();


    // --------------------------------------------------------
    // JOYSTICK NAVIGATION
    // --------------------------------------------------------

    int vy =
        joyVertical();


    if (
        vy < 0 &&
        fileCount > 0
    ) {

        fileIndex--;


        if (fileIndex < 0)
            fileIndex =
                fileCount - 1;
    }


    if (
        vy > 0 &&
        fileCount > 0
    ) {

        fileIndex++;


        if (fileIndex >= fileCount)
            fileIndex = 0;
    }


    // --------------------------------------------------------
    // KEYPAD
    // --------------------------------------------------------

    char key =
        getKey();

    // --------------------------------------------------------
    // BACK
    // --------------------------------------------------------

    if (key == '*') {

        // If inside a directory, go to its parent.
        if (currentDirectory != "/") {

            int lastSlash =
                currentDirectory.lastIndexOf('/');

            if (lastSlash <= 0) {

                currentDirectory = "/";

            } else {

                currentDirectory =
                    currentDirectory.substring(
                        0,
                        lastSlash
                    );
            }

            fileIndex = 0;
            loaded = false;

            return;
        }

        // Already at storage root -> leave file browser.
        returnHome();

        loaded = false;

        return;
    }


    // --------------------------------------------------------
    // OPEN
    // --------------------------------------------------------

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


        // ----------------------------------------------------
        // OPEN DIRECTORY
        // ----------------------------------------------------

        if (fileIsDirectory[fileIndex]) {

            currentDirectory =
                selected;

            fileIndex = 0;

            loaded = false;

            return;
        }


        // ----------------------------------------------------
        // OPEN FILE
        // ----------------------------------------------------

        openedFile =
            selected;

        currentApp =
            APP_FILE_VIEWER;

        loaded = false;
    }
}