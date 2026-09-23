#include "file_viewer.h"

#include "../../hardware/display.h"
#include "../../hardware/sd_card.h"
#include "../../hardware/keypad.h"

#include "../../core/app_state.h"
#include "../../core/navigation.h"


// ============================================================
// FILE VIEWER
// ============================================================

void handleFileViewer() {

    display.clearDisplay();

    drawHeader(
        openedFile.c_str()
    );


    // --------------------------------------------------------
    // FILE CHECK
    // --------------------------------------------------------

    if (!sdFileExists(openedFile.c_str())) {

        display.setCursor(
            2,
            20
        );

        display.println(
            "File not found"
        );

        display.display();

        if (getKey() == '*')
            currentApp = APP_FILE_BROWSER;

        return;
    }


    // --------------------------------------------------------
    // READ FILE
    // --------------------------------------------------------

    String content;

    if (!sdReadText(
        openedFile.c_str(),
        content
    )) {

        display.setCursor(
            2,
            20
        );

        display.println(
            "Cannot open"
        );

        display.display();

        if (getKey() == '*')
            currentApp = APP_FILE_BROWSER;

        return;
    }


    // --------------------------------------------------------
    // DISPLAY CONTENT
    // --------------------------------------------------------

    int y = 16;

    int start = 0;

    while (
        start < content.length() &&
        y < 54
    ) {

        int end =
            content.indexOf(
                '\n',
                start
            );

        if (end == -1)
            end = content.length();


        String line =
            content.substring(
                start,
                end
            );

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

        start = end + 1;
    }


    display.display();


    // --------------------------------------------------------
    // BACK
    // --------------------------------------------------------

    char key = getKey();

    if (key == '*') {

        currentApp =
            APP_FILE_BROWSER;
    }
}