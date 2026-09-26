// ============================================================
// MP3 PLAYER
// ============================================================

#include "mp3_player.h"

#include "../services/audio.h"
#include "../hardware/sd_card.h"
#include "../hardware/display.h"
#include "../hardware/keypad.h"
#include "../hardware/joystick.h"

#include "../services/wifi.h"

#include "../core/app_state.h"
#include "../core/navigation.h"

// ============================================================
// SETTINGS
// ============================================================

#define MP3_MAX_ENTRIES     32
#define MP3_VISIBLE_ENTRIES 5
#define MP3_JOY_REPEAT      180

// ============================================================
// SCREENS
// ============================================================

enum MP3Screen {
    MP3_BROWSER,
    MP3_NOW_PLAYING
};

static MP3Screen currentScreen = MP3_BROWSER;

// ============================================================
// BROWSER STATE
// ============================================================

static String currentPath = "/music";

static String entryNames[MP3_MAX_ENTRIES];
static bool entryIsDirectory[MP3_MAX_ENTRIES];

static int entryCount = 0;
static int selectedEntry = 0;
static int scrollOffset = 0;

// ============================================================
// PLAYBACK STATE
// ============================================================

static String currentSong = "";
static String currentSongPath = "";

static bool playerInitialized = false;

// ============================================================
// HELPERS
// ============================================================

static bool isMP3File(const String& name) {

    String lower = name;
    lower.toLowerCase();

    return lower.endsWith(".mp3");
}


// ============================================================
// DIRECTORY PATH
// ============================================================

static String buildEntryPath(int index) {

    if (index < 0 || index >= entryCount) {
        return "";
    }

    String path = currentPath;

    if (!path.endsWith("/")) {
        path += "/";
    }

    path += entryNames[index];

    return path;
}


// ============================================================
// LOAD DIRECTORY
// ============================================================

static void loadDirectory() {

    entryCount = 0;
    selectedEntry = 0;
    scrollOffset = 0;

    if (!sdListDirectory(
            currentPath.c_str(),
            entryNames,
            entryIsDirectory,
            MP3_MAX_ENTRIES,
            entryCount
        )) {

        Serial.print(
            "MP3: failed to read "
        );

        Serial.println(
            currentPath
        );

        entryCount = 0;

        return;
    }

    // Filter out non-MP3 files.
    // Directories are always kept.

    int writeIndex = 0;

    for (int i = 0; i < entryCount; i++) {

        if (
            entryIsDirectory[i] ||
            isMP3File(entryNames[i])
        ) {

            if (writeIndex != i) {

                entryNames[writeIndex] =
                    entryNames[i];

                entryIsDirectory[writeIndex] =
                    entryIsDirectory[i];
            }

            writeIndex++;
        }
    }

    entryCount = writeIndex;

    Serial.print(
        "MP3: loaded "
    );

    Serial.print(entryCount);

    Serial.print(
        " entries from "
    );

    Serial.println(
        currentPath
    );
}


// ============================================================
// ENTER DIRECTORY
// ============================================================

static void enterDirectory(int index) {

    if (
        index < 0 ||
        index >= entryCount ||
        !entryIsDirectory[index]
    ) {
        return;
    }

    String newPath =
        buildEntryPath(index);

    Serial.print(
        "MP3: entering "
    );

    Serial.println(
        newPath
    );

    currentPath = newPath;

    loadDirectory();
}


// ============================================================
// GO TO PARENT
// ============================================================

// ============================================================
// GO TO PARENT DIRECTORY
// ============================================================

static void goBackDirectory() {

    if (currentPath == "/music") {
        returnHome();
        return;
    }

    int slash =
        currentPath.lastIndexOf('/');

    if (slash <= 0) {

        currentPath = "/music";

    } else {

        currentPath =
            currentPath.substring(
                0,
                slash
            );
    }

    loadDirectory();
}

// ============================================================
// PLAY SELECTED FILE
// ============================================================

static void playSelected() {

    if (
        selectedEntry < 0 ||
        selectedEntry >= entryCount
    ) {
        return;
    }

    // Directory → enter it.

    if (entryIsDirectory[selectedEntry]) {

        enterDirectory(
            selectedEntry
        );

        return;
    }

    String name =
        entryNames[selectedEntry];

    if (!isMP3File(name)) {
        return;
    }

    String path =
        buildEntryPath(selectedEntry);

    Serial.println();
    Serial.println(
        "=============================="
    );

    Serial.print(
        "MP3 PLAYER: "
    );

    Serial.println(
        path
    );

    Serial.println(
        "=============================="
    );

    // Initialize Bluetooth only when
    // the user actually starts music.

    if (!playerInitialized) {

        Serial.println(
            "MP3: initializing audio..."
        );

        if (!initAudio()) {

            Serial.println(
                "MP3: audio initialization failed"
            );

            showMessage(
                "AUDIO ERROR",
                "Bluetooth failed",
                1200
            );

            return;
        }

        playerInitialized = true;
    }

    if (!audioPlay(path.c_str())) {

        Serial.println(
            "MP3: playback failed"
        );

        showMessage(
            "PLAY ERROR",
            "Could not play file",
            1200
        );

        return;
    }

    currentSong =
        name;

    currentSongPath =
        path;

    currentScreen =
        MP3_NOW_PLAYING;
}


// ============================================================
// DRAW BROWSER
// ============================================================

static void drawBrowser() {

    display.clearDisplay();

    drawHeader(
        "MUSIC"
    );

    if (entryCount == 0) {

        printCentered(
            "No MP3 files",
            28
        );

        printCentered(
            "in /music",
            40
        );

        display.display();

        return;
    }

    int visibleEnd =
        scrollOffset +
        MP3_VISIBLE_ENTRIES;

    if (visibleEnd > entryCount) {
        visibleEnd = entryCount;
    }

    for (
        int i = scrollOffset;
        i < visibleEnd;
        i++
    ) {

        int row =
            i - scrollOffset;

        int y =
            13 + row * 10;

        display.setCursor(
            0,
            y
        );

        // Selection marker.

        if (i == selectedEntry) {
            display.print(">");
        } else {
            display.print(" ");
        }

        // Directory marker.

        if (entryIsDirectory[i]) {
            display.print("[");
        } else {
            display.print(" ");
        }

        String name =
            entryNames[i];

        // Fit the OLED width.

        if (name.length() > 18) {

            name =
                name.substring(
                    0,
                    18
                );
        }

        display.print(
            name
        );

        if (entryIsDirectory[i]) {
            display.print("]");
        }
    }

    display.display();
}


// ============================================================
// DRAW NOW PLAYING
// ============================================================

static void drawNowPlaying() {

    display.clearDisplay();

    drawHeader(
        "NOW PLAYING"
    );

    String name =
        currentSong;

    if (name.length() > 20) {

        name =
            name.substring(
                0,
                20
            );
    }

    printCentered(
        name,
        25
    );

    printCentered(
        "PLAYING",
        39
    );

    printCentered(
        "* BACK / STOP",
        53
    );

    display.display();
}


// ============================================================
// MOVE SELECTION
// ============================================================

static void moveSelection(int direction) {

    if (entryCount <= 0) {
        return;
    }

    selectedEntry +=
        direction;

    if (selectedEntry < 0) {

        selectedEntry =
            entryCount - 1;

    } else if (
        selectedEntry >= entryCount
    ) {

        selectedEntry = 0;
    }

    // Scroll down.

    if (
        selectedEntry >=
        scrollOffset +
        MP3_VISIBLE_ENTRIES
    ) {

        scrollOffset =
            selectedEntry -
            MP3_VISIBLE_ENTRIES +
            1;
    }

    // Scroll up.

    if (
        selectedEntry <
        scrollOffset
    ) {

        scrollOffset =
            selectedEntry;
    }
}


// ============================================================
// BROWSER INPUT
// ============================================================

static void handleBrowserInput() {

    // --------------------------------------------------------
    // JOYSTICK
    // --------------------------------------------------------

    int vertical =
        joyVertical(
            MP3_JOY_REPEAT
        );

    if (vertical != 0) {

        moveSelection(
            vertical
        );

        return;
    }

    // --------------------------------------------------------
    // KEYPAD
    // --------------------------------------------------------

    char key =
        getKey();

    if (!key) {
        return;
    }

    switch (key) {

        // SELECT
        case 'D':

            playSelected();

            break;

        // BACK
        case '*':

            goBackDirectory();

            break;

        default:
            break;
    }
}


// ============================================================
// NOW PLAYING INPUT
// ============================================================

static void handleNowPlayingInput() {

    // Keep feeding the audio pipeline.

    audioUpdate();

    char key =
        getKey();

    if (!key) {
        return;
    }

    switch (key) {

        // ----------------------------------------------------
        // D = STOP + RETURN TO BROWSER
        // ----------------------------------------------------

        case 'D':

            audioStop();

            currentScreen =
                MP3_BROWSER;

            break;

        // ----------------------------------------------------
        // * = STOP + RETURN TO BROWSER
        // ----------------------------------------------------

        case '*':

            audioStop();

            currentScreen =
                MP3_BROWSER;

            break;

        default:
            break;
    }
}


// ============================================================
// INITIALIZATION
// ============================================================

void initMP3Player() {

    currentScreen =
        MP3_BROWSER;

    currentPath =
        "/music";

    selectedEntry =
        0;

    scrollOffset =
        0;

    currentSong =
        "";

    currentSongPath =
        "";

    loadDirectory();

    Serial.println(
        "MP3 PLAYER: initialized"
    );
}


// ============================================================
// MAIN MP3 PLAYER HANDLER
// ============================================================

void handleMP3Player() {

    // Audio MUST continue updating while
    // the player is active.

    if (
        currentScreen ==
        MP3_NOW_PLAYING
    ) {

        handleNowPlayingInput();

        drawNowPlaying();

        return;
    }

    // Browser.

    handleBrowserInput();

    drawBrowser();
}

void enterMP3Player() {

    stopWiFi();

    initMP3Player();

    currentApp = APP_MP3PLAYER;
}