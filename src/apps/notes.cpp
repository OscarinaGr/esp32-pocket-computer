#include "notes.h"

#include "../hardware/sd_card.h"
#include "../hardware/display.h"
#include "../hardware/keypad.h"
#include "../hardware/buttons.h"

#include "../input/t9.h"

#include "../core/navigation.h"
#include "../core/app_state.h"


// ============================================================
// NOTES
// ============================================================

void handleNotes() {

    static bool editing = false;

    static String noteText = "";
    static bool capsOn = false;


    // ========================================================
    // NOTES MENU
    // ========================================================

    if (!editing) {

        display.clearDisplay();

        drawHeader(
            "NOTES"
        );


        display.setCursor(
            2,
            18
        );

        display.println(
            "1 = new note"
        );


        display.setCursor(
            2,
            30
        );

        display.println(
            "A = view note"
        );


        display.setCursor(
            2,
            42
        );

        display.println(
            "2 = back"
        );


        display.display();


        char key =
            getKey();


        // ----------------------------------------------------
        // NEW NOTE
        // ----------------------------------------------------

        if (key == 'D') {

            editing = true;

            noteText = "";
            capsOn = false;

            textBuffer = "";

            resetT9();

            return;
        }


        // ----------------------------------------------------
        // VIEW NOTES
        // ----------------------------------------------------

        if (key == 'A') {

            if (
                sdFileExists(
                    "/notes.txt"
                )
            ) {

                openedFile =
                    "/notes.txt";

                currentApp =
                    APP_FILE_VIEWER;
            }

            return;
        }


        // ----------------------------------------------------
        // BACK
        // ----------------------------------------------------

        if (key == '*') {

            returnHome();

            return;
        }


        return;
    }


    // ========================================================
    // NOTE EDITOR
    // ========================================================

    drawT9Input(
        "NEW NOTE",
        noteText,
        capsOn
    );


    char key =
        keypad.getKey();


    if (!key) {

        if (
            buttonPressed(
                BUTTON_1
            )
        )
            key = 'D';

        else if (
            buttonPressed(
                BUTTON_2
            )
        )
            key = '*';
    }


    // --------------------------------------------------------
    // CANCEL
    // --------------------------------------------------------

    if (key == '*') {

        editing = false;

        return;
    }


    // --------------------------------------------------------
    // SAVE
    // --------------------------------------------------------

    if (key == 'D') {

        if (
            sdAppendLine(
                "/notes.txt",
                noteText
            )
        ) {

            showMessage(
                "NOTE SAVED",
                "",
                1000
            );

        } else {

            showMessage(
                "SD WRITE ERROR",
                "",
                1000
            );
        }


        editing = false;

        return;
    }


    // --------------------------------------------------------
    // CAPS
    // --------------------------------------------------------

    if (key == '#') {

        capsOn =
            !capsOn;

        return;
    }


    // --------------------------------------------------------
    // BACKSPACE
    // --------------------------------------------------------

    if (key == 'C') {

        if (
            noteText.length() > 0
        ) {

            noteText.remove(
                noteText.length() - 1
            );
        }

        return;
    }


    // --------------------------------------------------------
    // T9 INPUT
    // --------------------------------------------------------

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