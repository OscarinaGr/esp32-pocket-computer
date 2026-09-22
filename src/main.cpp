#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <Keypad.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <SPI.h>
#include <SD.h>

#include "core/app_state.h"
#include "hardware/hardware.h"
#include "config.h"

// ============================================================
// BUTTONS (SELECT / BACK)
// ============================================================

#define BUTTON_1 16   // SELECT
#define BUTTON_2 17   // BACK

unsigned long lastButton1Time = 0;
unsigned long lastButton2Time = 0;

const unsigned long BUTTON_DEBOUNCE = 180;


// ============================================================
// JOYSTICK
// ============================================================

#define JOY_X_PIN 34
#define JOY_Y_PIN 35

#define JOY_CENTER 2048
#define JOY_INVERT_Y true
#define JOY_INVERT_X true

// Vertical = scrolling. Kept sensitive/fast for easy navigation.
#define JOY_Y_DEADZONE   500
#define JOY_Y_REPEAT_MS  180

// Horizontal = paging. Deliberately less sensitive: bigger
// deadzone + longer cooldown, so pages don't change by accident.
#define JOY_X_DEADZONE   1000
#define JOY_X_REPEAT_MS  550
const int T9_SCROLL_STEP = 8;

const unsigned long T9_SCROLL_REPEAT_MS = 100;
unsigned long lastT9ScrollTime = 0;

// Used for real-time game movement (Snake), no repeat cooldown,
// just a deadzone.
#define JOY_GAME_DEADZONE 700

unsigned long lastJoyYTime = 0;
unsigned long lastJoyXTime = 0;

struct JoyDir {
  bool up, down, left, right;
};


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





// ============================================================
// GENERAL UI
// ============================================================

int menuIndex = 0;

unsigned long lastScreenUpdate = 0;


// ============================================================
// HOME MENU (paged)
// ============================================================

const char* homePage0[] = {

  "Calendar",
  "Notes",
  "Files",
  "WiFi",
  "Calculator",
  "Snake",
  "Pong",
  "Flappy",
  "System",
  "Diagnostics"

};

const int HOME_PAGE0_COUNT =
  sizeof(homePage0) / sizeof(homePage0[0]);

const char* homePage1[] = {

  "WikiReader"

};

const int HOME_PAGE1_COUNT =
  sizeof(homePage1) / sizeof(homePage1[0]);

const int HOME_PAGE_COUNT = 2;

int homePageIndex = 0;

const char* TAVILY_API_KEY = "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";

// ============================================================
// TAVILY SEARCH
// ============================================================

String tavilySearch(String query) {

    HTTPClient http;

    String url = "https://api.tavily.com/search";

    http.begin(url);

    http.addHeader("Content-Type", "application/json");
    http.addHeader("Authorization", String("Bearer ") + TAVILY_API_KEY);

    // Build JSON request
    JsonDocument requestDoc;

    requestDoc["query"] = query;
    requestDoc["search_depth"] = "basic";
    requestDoc["include_answer"] = true;
    requestDoc["include_raw_content"] = false;
    requestDoc["max_results"] = 1;

    String requestBody;
    serializeJson(requestDoc, requestBody);

    int httpCode = http.POST(requestBody);

    if (httpCode != 200) {
        String error = http.getString();

        Serial.print("Tavily HTTP error: ");
        Serial.println(httpCode);
        Serial.println(error);

        http.end();
        return "Search failed";
    }

    String payload = http.getString();

    http.end();

    // Parse response
    JsonDocument doc;

    DeserializationError error =
        deserializeJson(doc, payload);

    if (error) {
        Serial.println("Tavily JSON error");
        return "JSON error";
    }

    // Tavily's generated answer
    String answer = doc["answer"] | "";

    if (answer.length() > 0) {
        return answer;
    }

    // Fallback: use the search results
    JsonArray results = doc["results"];

    if (results.isNull() || results.size() == 0) {
        return "No results found";
    }

    String output = "";

    for (JsonObject result : results) {

        String title =
            result["title"] | "";

        String content =
            result["content"] | "";

        if (title.length() > 0) {
            output += title;
            output += "\n";
        }

        if (content.length() > 0) {
            output += content;
            output += "\n";
        }

        output += "\n";
    }

    return output;
}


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
// TEXT INPUT
// ============================================================

String textBuffer = "";

int textCursor = 0;


// ============================================================
// T9 / NOKIA MULTI-TAP INPUT
// ============================================================

// Each key cycles through its letters, then its own digit,
// then wraps. '0' cycles space then 0. '1' cycles punctuation.
const char* t9Map[10] = {

  " 0",         // 0
  "qwe1",    // 1
  "rty2",       // 2
  "uiop3",       // 3
  "asd4",       // 4
  "fgh5",       // 5
  "jkl;\":'6",       // 6
  "zxc7",      // 7
  "vbn8",       // 8
  "m,.?<>/9"       // 9

};

char lastT9Key = 0;

int t9Index = 0;

unsigned long lastT9Time = 0;

const unsigned long T9_TIMEOUT = 900;

const int T9_TEXT_X = 2;
const int T9_TEXT_Y = 22;

// From x=2 to the right edge of the 128px display.
const int T9_TEXT_WIDTH = SCREEN_WIDTH - T9_TEXT_X;


int t9ScrollOffset = 0;

// ============================================================
// WIKIREADER
// ============================================================

enum WikiScreen {
  WIKI_MENU,
  WIKI_SEARCH,
  WIKI_RESULT,
  WIKI_LIBRARY,
  WIKI_LIBRARY_VIEW
};

WikiScreen wikiScreen = WIKI_MENU;

String wikiQuery = "";
String wikiResult = "";

String wikiTitle = "";
String wikiSummary = "";
String wikiURL = "";

bool wikiCapsOn = false;

int wikiPage = 0;
int wikiScroll = 0;

const int WIKI_PAGE_COUNT = 2;


// ------------------------------------------------------------
// WIKI LIBRARY
// ------------------------------------------------------------

#define WIKI_LIBRARY_MAX 20

String wikiLibraryNames[WIKI_LIBRARY_MAX];
String wikiLibraryPaths[WIKI_LIBRARY_MAX];

int wikiLibraryCount = 0;
int wikiLibraryIndex = 0;

String wikiOpenedLibraryPath = "";


// ------------------------------------------------------------
// WIKI TEXT LAYOUT
// ------------------------------------------------------------

const int WIKI_CHARS_PER_LINE = 20;
const int WIKI_VISIBLE_LINES = 4;


// ============================================================
// CALCULATOR
// ============================================================

String calcInput = "";
String calcResult = "";


// ============================================================
// SNAKE
// ============================================================

#define SNAKE_MAX 64

int snakeX[SNAKE_MAX];
int snakeY[SNAKE_MAX];

int snakeLength;

int foodX;
int foodY;

int snakeDX;
int snakeDY;

bool snakeGameOver = false;

unsigned long lastSnakeMove = 0;

int snakeScore = 0;


// ============================================================
// PONG
// ============================================================

int pongBallX, pongBallY;
int pongBallDX, pongBallDY;
int pongPaddleY;
int pongScore;
bool pongGameOver;

unsigned long lastPongMove = 0;


// ============================================================
// FLAPPY
// ============================================================

int flapY;
int flapVel;
int pipeX;
int pipeGapY;
int flapScore;
bool flapGameOver;

unsigned long lastFlapMove = 0;


// ============================================================
// FUNCTION DECLARATIONS
// ============================================================

char getKey();

bool buttonPressed(int pin);

int joyVertical();
int joyHorizontal();
JoyDir readJoystickDirection();

void drawHome();
void drawHeader(const char* title);

void handleHome();
void handleCalendar();
void handleNotes();
void handleFiles();
void handleFileViewer();
void handleWiFi();
void handleSystem();
void handleDiagnostics();
void handleCalculator();
void handleSnake();
void handlePong();
void handleFlappy();
void handleWikiReader();
void handleClockSettings();

void returnHome();

void printCentered(String text, int y);

void scanFiles(String path);

void createDirectories();

void showMessage(String line1, String line2, int delayMs = 1000);

void t9Process(char key, String &target, bool capsOn);

void drawT9Input(String title, String text, bool capsOn);

void resetSnake();
void spawnFood();
void moveSnake();
void drawSnake();

void resetPong();
void movePongBall();
void drawPong();

void resetFlappy();
void moveFlappy();
void drawFlappy();

void scanI2C();
void calculateExpression();

int changePage(
  int currentPage,
  int pageCount,
  int direction
);

int changeScroll(
  int currentScroll,
  int maxScroll,
  int direction
);

enum T9Action {
  T9_NONE,
  T9_CHANGED,
  T9_CONFIRM,
  T9_CANCEL
};

T9Action handleT9Input(
  String &target,
  bool &capsOn
);

void drawWikiMenu();
void handleWikiMenu();

void drawWikiSearch();
void handleWikiSearch();

void drawWikiResult();
void handleWikiResult();

void scanWikiLibrary();
void drawWikiLibrary();
void handleWikiLibrary();

void drawWikiLibraryView();
void handleWikiLibraryView();

bool wikipediaSearch(String query);
String urlEncode(String text);

bool saveWikiToLibrary();
bool loadWikiFromLibrary(String path);

String sanitizeFilename(String text);
String readWikiField(File &f, String field);

int countWrappedLines(String text);
String getWrappedLine(String text, int targetLine);

void resetWikiReader();

int getT9MaxScroll(const String &text);
int getTextPixelWidth(const String& text);

// ============================================================
// SETUP
// ============================================================

void setup() {

  Serial.begin(115200);

  delay(500);

  Serial.println();
  Serial.println("==============================");
  Serial.println(" ESP32 POCKET COMPUTER");
  Serial.println(" Prototype v2");
  Serial.println("==============================");

  initHardware();


  // ----------------------------------------------------------
  // BUTTONS
  // ----------------------------------------------------------

  pinMode(BUTTON_1, INPUT_PULLUP);
  pinMode(BUTTON_2, INPUT_PULLUP);


  // ----------------------------------------------------------
  // JOYSTICK
  // ----------------------------------------------------------

  analogReadResolution(12);


  // ----------------------------------------------------------
  // I2C
  // ----------------------------------------------------------

  







  // ----------------------------------------------------------
  // WIFI
  // ----------------------------------------------------------

  WiFi.mode(WIFI_STA);

  WiFi.disconnect(true);

  delay(100);


  // ----------------------------------------------------------
  // DONE
  // ----------------------------------------------------------

  currentApp = APP_HOME;

  menuIndex = 0;
  homePageIndex = 0;

  display.clearDisplay();
  display.display();
}


// ============================================================
// LOOP
// ============================================================

void loop() {

  switch (currentApp) {

    case APP_HOME:
      handleHome();
      break;

    case APP_CALENDAR:
      handleCalendar();
      break;

    case APP_NOTES:
      handleNotes();
      break;

    case APP_FILES:
      handleFiles();
      break;

    case APP_FILE_VIEWER:
      handleFileViewer();
      break;

    case APP_WIFI:
      handleWiFi();
      break;

    case APP_SYSTEM:
      handleSystem();
      break;

    case APP_DIAGNOSTICS:
      handleDiagnostics();
      break;

    case APP_CALCULATOR:
      handleCalculator();
      break;

    case APP_SNAKE:
      handleSnake();
      break;

    case APP_PONG:
      handlePong();
      break;

    case APP_FLAPPY:
      handleFlappy();
      break;

    case APP_WIKIREADER:
      handleWikiReader();
      break;

    case APP_CLOCK_SETTINGS:
      handleClockSettings();
      break;
  }

  delay(5);
}


// ============================================================
// INPUT HELPERS
// ============================================================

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


bool buttonPressed(int pin) {

  unsigned long &lastTime =
    (pin == BUTTON_1) ? lastButton1Time : lastButton2Time;

  if (digitalRead(pin) == LOW) {

    if (millis() - lastTime > BUTTON_DEBOUNCE) {

      lastTime = millis();

      return true;
    }
  }

  return false;
}


// Discrete, debounced vertical read for scrolling menus/lists.
// Returns -1 (up), 1 (down), or 0. Fast repeat, small deadzone
// -> easy, responsive scrolling.
int joyVertical() {

  int raw = analogRead(JOY_Y_PIN);
  int delta = raw - JOY_CENTER;

  if (JOY_INVERT_Y) delta = -delta;

  if (abs(delta) < JOY_Y_DEADZONE) return 0;

  if (millis() - lastJoyYTime < JOY_Y_REPEAT_MS) return 0;

  lastJoyYTime = millis();

  return (delta < 0) ? -1 : 1;
}


// Discrete, debounced horizontal read for changing pages.
// Returns -1 (left), 1 (right), or 0. Bigger deadzone + longer
// cooldown than joyVertical() on purpose -> "less sensitive",
// so it takes a deliberate push to flip a page.
int joyHorizontal() {

  int raw = analogRead(JOY_X_PIN);
  int delta = raw - JOY_CENTER;

  if (JOY_INVERT_X) delta = -delta;  

  if (abs(delta) < JOY_X_DEADZONE) return 0;

  if (millis() - lastJoyXTime < JOY_X_REPEAT_MS) return 0;

  lastJoyXTime = millis();

  return (delta < 0) ? -1 : 1;
}


// Raw 4-direction read for real-time game movement (Snake).
// No repeat cooldown here -- the caller's own move timer
// handles pacing. Y is inverted the same way as everywhere else.
JoyDir readJoystickDirection() {

  JoyDir d = { false, false, false, false };

  int rx = analogRead(JOY_X_PIN) - JOY_CENTER;
  int ry = analogRead(JOY_Y_PIN) - JOY_CENTER;

  if (JOY_INVERT_Y) ry = -ry;
  if (JOY_INVERT_X) rx = -rx;

  if (abs(rx) > abs(ry)) {

    if (rx > JOY_GAME_DEADZONE) d.right = true;
    else if (rx < -JOY_GAME_DEADZONE) d.left = true;

  } else {

    if (ry > JOY_GAME_DEADZONE) d.down = true;
    else if (ry < -JOY_GAME_DEADZONE) d.up = true;
  }

  return d;
}


// ============================================================
// REUSABLE PAGE / SCROLL HELPERS
// ============================================================

int changePage(
  int currentPage,
  int pageCount,
  int direction
) {

  currentPage += direction;

  if (currentPage < 0)
    currentPage = pageCount - 1;

  if (currentPage >= pageCount)
    currentPage = 0;

  return currentPage;
}


int changeScroll(
  int currentScroll,
  int maxScroll,
  int direction
) {

  currentScroll += direction;

  if (currentScroll < 0)
    currentScroll = 0;

  if (currentScroll > maxScroll)
    currentScroll = maxScroll;

  return currentScroll;
}

void handleT9HorizontalScroll(String &target) {

  int x = analogRead(JOY_X_PIN);

  if (JOY_INVERT_X)
    x = 4095 - x;

  if (
    millis() - lastT9ScrollTime <
    T9_SCROLL_REPEAT_MS
  )
    return;


  bool moved = false;


  // ----------------------------------------------------------
  // LEFT
  // ----------------------------------------------------------

  if (
    x <
    JOY_CENTER - JOY_X_DEADZONE
  ) {

    t9ScrollOffset -= T9_SCROLL_STEP;

    moved = true;
  }


  // ----------------------------------------------------------
  // RIGHT
  // ----------------------------------------------------------

  else if (
    x >
    JOY_CENTER + JOY_X_DEADZONE
  ) {

    t9ScrollOffset += T9_SCROLL_STEP;

    moved = true;
  }


  if (!moved)
    return;


  // ----------------------------------------------------------
  // Clamp to the actual text width
  // ----------------------------------------------------------

  int maxScroll =
    getT9MaxScroll(target);


  t9ScrollOffset =
    constrain(
      t9ScrollOffset,
      0,
      maxScroll
    );


  lastT9ScrollTime =
    millis();
}

// ============================================================
// HOME
// ============================================================

void drawHome() {

  display.clearDisplay();

  DateTime now = rtc.now();

  char timeBuffer[10];

  sprintf(
    timeBuffer,
    "%02d:%02d:%02d",
    now.hour(),
    now.minute(),
    now.second()
  );

  display.setTextSize(2);

  printCentered(
    String(timeBuffer),
    0
  );

  display.setTextSize(1);

  char dateBuffer[20];

  sprintf(
    dateBuffer,
    "%02d/%02d/%04d",
    now.day(),
    now.month(),
    now.year()
  );

  display.setCursor(2, 18);
  display.print(dateBuffer);

  // Page indicator, right-aligned on the date row so it never
  // collides with the big clock text above it.
  char pageBuf[8];

  sprintf(
    pageBuf,
    "P%d/%d",
    homePageIndex + 1,
    HOME_PAGE_COUNT
  );

  int16_t px1, py1;
  uint16_t pw, ph;

  display.getTextBounds(
    pageBuf, 0, 18, &px1, &py1, &pw, &ph
  );

  display.setCursor(128 - pw - 2, 18);
  display.print(pageBuf);


  // ----------------------------------------------------------
  // MENU
  // ----------------------------------------------------------

  const char** items;
  int count;

  if (homePageIndex == 0) {
    items = homePage0;
    count = HOME_PAGE0_COUNT;
  } else {
    items = homePage1;
    count = HOME_PAGE1_COUNT;
  }

  int start =
    (menuIndex / 4) * 4;

  for (int i = 0; i < 4; i++) {

    int index = start + i;

    if (index >= count)
      break;

    int y = 30 + i * 8;

    if (index == menuIndex) {

      display.fillRect(
        0,
        y - 1,
        128,
        8,
        SSD1306_WHITE
      );

      display.setTextColor(
        SSD1306_BLACK
      );

    } else {

      display.setTextColor(
        SSD1306_WHITE
      );
    }

    display.setCursor(3, y);

    display.print(
      index == menuIndex ? "> " : "  "
    );

    display.print(
      items[index]
    );

    display.setTextColor(
      SSD1306_WHITE
    );
  }

  display.display();
}


void handleHome() {

  static unsigned long lastDraw = 0;

  if (millis() - lastDraw > 200) {

    drawHome();

    lastDraw = millis();
  }


  int count =
    (homePageIndex == 0) ? HOME_PAGE0_COUNT : HOME_PAGE1_COUNT;


  int vy = joyVertical();

  if (vy < 0) {

    menuIndex--;

    if (menuIndex < 0)
      menuIndex = count - 1;
  }

  if (vy > 0) {

    menuIndex++;

    if (menuIndex >= count)
      menuIndex = 0;
  }


  int hx = joyHorizontal();

  if (hx != 0) {

    homePageIndex += hx;

    if (homePageIndex < 0)
      homePageIndex = HOME_PAGE_COUNT - 1;

    if (homePageIndex >= HOME_PAGE_COUNT)
      homePageIndex = 0;

    menuIndex = 0;
  }


  char key = getKey();

  if (key == 'D') {

    if (homePageIndex == 0) {

      switch (menuIndex) {

        case 0:
          currentApp = APP_CALENDAR;
          break;

        case 1:
          currentApp = APP_NOTES;
          break;

        case 2:
          currentApp = APP_FILES;
          break;

        case 3:
          currentApp = APP_WIFI;
          break;

        case 4:
          currentApp = APP_CALCULATOR;
          break;

        case 5:
          resetSnake();
          currentApp = APP_SNAKE;
          break;

        case 6:
          resetPong();
          currentApp = APP_PONG;
          break;

        case 7:
          resetFlappy();
          currentApp = APP_FLAPPY;
          break;

        case 8:
          currentApp = APP_SYSTEM;
          break;

        case 9:
          currentApp = APP_DIAGNOSTICS;
          break;
      }

    } else {

      // Page 2 placeholder.
      currentApp = APP_WIKIREADER;
    }
  }
}

// ============================================================
// URL ENCODING
// ============================================================

String urlEncode(String text) {

  String encoded = "";

  const char *hex = "0123456789ABCDEF";

  for (int i = 0; i < text.length(); i++) {

    char c = text[i];

    if (
      (c >= 'a' && c <= 'z') ||
      (c >= 'A' && c <= 'Z') ||
      (c >= '0' && c <= '9') ||
      c == '-' ||
      c == '_' ||
      c == '.' ||
      c == '~'
    ) {

      encoded += c;

    } else if (c == ' ') {

      encoded += "%20";

    } else {

      encoded += '%';
      encoded += hex[(c >> 4) & 0x0F];
      encoded += hex[c & 0x0F];
    }
  }

  return encoded;
}

// ============================================================
// WIKIPEDIA CROSS-CHECK
// ============================================================

bool wikipediaSearch(String query) {

  wikiTitle = "";
  wikiSummary = "";
  wikiURL = "";

  HTTPClient http;

  String searchURL =
    "https://en.wikipedia.org/w/api.php"
    "?action=query"
    "&list=search"
    "&format=json"
    "&utf8=1"
    "&srlimit=1"
    "&srsearch=" +
    urlEncode(query);

  http.begin(searchURL);

  int code = http.GET();

  if (code != 200) {

    Serial.print("Wikipedia search HTTP error: ");
    Serial.println(code);

    http.end();

    return false;
  }

  String payload = http.getString();

  http.end();


  JsonDocument searchDoc;

  DeserializationError error =
    deserializeJson(searchDoc, payload);

  if (error) {

    Serial.println("Wikipedia search JSON error");

    return false;
  }


  JsonArray results =
    searchDoc["query"]["search"];

  if (
    results.isNull() ||
    results.size() == 0
  ) {

    return false;
  }


  String title =
    results[0]["title"] | "";

  if (title.length() == 0)
    return false;


  // ----------------------------------------------------------
  // Fetch Wikipedia summary
  // ----------------------------------------------------------

  String summaryURL =
    "https://en.wikipedia.org/api/rest_v1/page/summary/" +
    urlEncode(title);

  HTTPClient summaryHTTP;

  summaryHTTP.begin(summaryURL);

  int summaryCode =
    summaryHTTP.GET();

  if (summaryCode != 200) {

    Serial.print("Wikipedia summary HTTP error: ");
    Serial.println(summaryCode);

    summaryHTTP.end();

    return false;
  }

  String summaryPayload =
    summaryHTTP.getString();

  summaryHTTP.end();


  JsonDocument summaryDoc;

  error =
    deserializeJson(
      summaryDoc,
      summaryPayload
    );

  if (error) {

    Serial.println(
      "Wikipedia summary JSON error"
    );

    return false;
  }


  wikiTitle =
    summaryDoc["title"] | title;

  wikiSummary =
    summaryDoc["extract"] | "";

  wikiURL =
    summaryDoc["content_urls"]["desktop"]["page"] | "";


  return (
    wikiSummary.length() > 0
  );
}

// ============================================================
// WIKIREADER
// ============================================================

// ============================================================
// WIKI MENU
// ============================================================

void drawWikiMenu() {

  display.clearDisplay();

  drawHeader("WIKIREADER");

  display.setCursor(0, 18);

  display.print("Search the web or");

  display.setCursor(0, 28);

  display.print("read saved research.");


  static int selected = 0;

  const char* options[] = {
    "New Search",
    "Library"
  };


  for (int i = 0; i < 2; i++) {

    int y = 40 + i * 9;

    if (i == selected) {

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

    display.setCursor(2, y);

    display.print(
      i == selected ? "> " : "  "
    );

    display.print(
      options[i]
    );

    display.setTextColor(
      SSD1306_WHITE
    );
  }


  display.display();


  int vy = joyVertical();

  if (vy < 0) {

    selected--;

    if (selected < 0)
      selected = 1;
  }

  if (vy > 0) {

    selected++;

    if (selected > 1)
      selected = 0;
  }


  char key = getKey();


  if (key == 'D') {

    if (selected == 0) {

      wikiQuery = "";
      wikiCapsOn = false;

      t9ScrollOffset = 0;
      lastT9Key = 0;
      t9Index = 0;
      lastT9Time = 0;

      wikiScreen = WIKI_SEARCH;

    } else {

      scanWikiLibrary();

      wikiLibraryIndex = 0;

      wikiScreen = WIKI_LIBRARY;
    }
  }


  if (key == '*') {

    resetWikiReader();

    returnHome();
  }
}


void handleWikiMenu() {

  drawWikiMenu();
}

// ============================================================
// WIKI SEARCH
// ============================================================

void drawWikiSearch() {

  drawT9Input(
    "SEARCH WEB",
    wikiQuery,
    wikiCapsOn
  );
}


void handleWikiSearch() {

  drawWikiSearch();


  T9Action action =
    handleT9Input(
      wikiQuery,
      wikiCapsOn
    );


  if (action == T9_CANCEL) {

    wikiQuery = "";
    wikiCapsOn = false;

    wikiScreen = WIKI_MENU;

    return;
  }


  if (action != T9_CONFIRM)
    return;


  if (wikiQuery.length() == 0) {

    showMessage(
      "ENTER SEARCH",
      "Query is empty"
    );

    return;
  }


  // ----------------------------------------------------------
  // SEARCHING
  // ----------------------------------------------------------

  display.clearDisplay();

  drawHeader("SEARCHING");

  display.setCursor(0, 20);

  display.print(
    wikiQuery.substring(0, 20)
  );

  display.setCursor(0, 34);

  display.print("Tavily...");

  display.display();


  wikiResult =
    tavilySearch(wikiQuery);


  display.clearDisplay();

  drawHeader("SEARCHING");

  display.setCursor(0, 20);

  display.print("Wikipedia...");

  display.display();


  wikipediaSearch(
    wikiQuery
  );


  wikiPage = 0;
  wikiScroll = 0;

  wikiScreen = WIKI_RESULT;
}

// ============================================================
// WIKI RESULT
// ============================================================

void drawWikiResult() {

  display.clearDisplay();

  drawHeader("WIKIREADER");


  // ==========================================================
  // PAGE 1 — TAVILY
  // ==========================================================

  if (wikiPage == 0) {

    display.setCursor(0, 12);

    display.print("WEB ANSWER");


    int totalLines =
      countWrappedLines(wikiResult);

    int maxScroll =
      max(
        0,
        totalLines - WIKI_VISIBLE_LINES
      );


    if (wikiScroll > maxScroll)
      wikiScroll = maxScroll;


    for (int i = 0; i < WIKI_VISIBLE_LINES; i++) {

      int lineIndex =
        wikiScroll + i;

      if (lineIndex >= totalLines)
        break;

      String line =
        getWrappedLine(
          wikiResult,
          lineIndex
        );

      display.setCursor(
        0,
        22 + i * 8
      );

      display.print(line);
    }


    display.setCursor(0, 56);

    display.print(
      "Joy: scroll, page A: save"
    );
  }


  // ==========================================================
  // PAGE 2 — WIKIPEDIA
  // ==========================================================

  else {

    if (wikiTitle.length() == 0) {

      display.setCursor(0, 20);

      display.print(
        "Wikipedia match"
      );

      display.setCursor(0, 32);

      display.print(
        "not found."
      );

      display.setCursor(0, 56);

      display.print(
        "L/R page  * back"
      );

    } else {

      display.setCursor(0, 12);

      String title =
        wikiTitle;

      if (title.length() > 20)
        title =
          title.substring(0, 20);

      display.print(title);


      int totalLines =
        countWrappedLines(
          wikiSummary
        );

      int maxScroll =
        max(
          0,
          totalLines - WIKI_VISIBLE_LINES
        );


      if (wikiScroll > maxScroll)
        wikiScroll = maxScroll;


      for (int i = 0; i < WIKI_VISIBLE_LINES; i++) {

        int lineIndex =
          wikiScroll + i;

        if (lineIndex >= totalLines)
          break;

        String line =
          getWrappedLine(
            wikiSummary,
            lineIndex
          );

        display.setCursor(
          0,
          22 + i * 8
        );

        display.print(line);
      }


      display.setCursor(0, 56);

      display.print(
        "U/D scroll  L/R page"
      );
    }
  }


  // ==========================================================
  // PAGE INDICATOR
  // ==========================================================

  display.setCursor(
    104,
    0
  );

  display.print("P");

  display.print(
    wikiPage + 1
  );

  display.print("/");

  display.print(
    WIKI_PAGE_COUNT
  );


  display.display();
}

void handleWikiResult() {

  drawWikiResult();


  // ----------------------------------------------------------
  // SCROLL
  // ----------------------------------------------------------

  int vy =
    joyVertical();

  if (vy != 0) {

    String text =
      wikiPage == 0
        ? wikiResult
        : wikiSummary;

    int totalLines =
      countWrappedLines(text);

    int maxScroll =
      max(
        0,
        totalLines - WIKI_VISIBLE_LINES
      );

    wikiScroll =
      changeScroll(
        wikiScroll,
        maxScroll,
        vy
      );
  }


  // ----------------------------------------------------------
  // PAGE
  // ----------------------------------------------------------

  int hx =
    joyHorizontal();

  if (hx != 0) {

    wikiPage =
      changePage(
        wikiPage,
        WIKI_PAGE_COUNT,
        hx
      );

    wikiScroll = 0;
  }


  // ----------------------------------------------------------
  // KEYPAD
  // ----------------------------------------------------------

  char key =
    getKey();


  // ----------------------------------------------------------
  // SAVE
  // ----------------------------------------------------------

  if (key == 'A') {

    if (saveWikiToLibrary()) {

      showMessage(
        "SAVED",
        "Added to library"
      );

    } else {

      showMessage(
        "SAVE FAILED",
        "Check SD card"
      );
    }

    return;
  }


  // ----------------------------------------------------------
  // BACK
  // ----------------------------------------------------------

  if (key == '*') {

    // IMPORTANT:
    // Don't go home.
    // Return to WikiReader's own menu.

    wikiPage = 0;
    wikiScroll = 0;

    wikiScreen = WIKI_MENU;

    return;
  }
}

// ============================================================
// WIKI TEXT WRAPPING
// ============================================================

int countWrappedLines(String text) {

  if (text.length() == 0)
    return 0;


  int lines = 1;
  int chars = 0;


  for (int i = 0; i < text.length(); i++) {

    char c = text[i];


    if (c == '\n') {

      lines++;
      chars = 0;

      continue;
    }


    chars++;

    if (chars >= WIKI_CHARS_PER_LINE) {

      lines++;
      chars = 0;
    }
  }


  return lines;
}


String getWrappedLine(
  String text,
  int targetLine
) {

  int currentLine = 0;
  String line = "";


  for (int i = 0; i < text.length(); i++) {

    char c = text[i];


    if (c == '\n') {

      if (currentLine == targetLine)
        return line;

      currentLine++;
      line = "";

      continue;
    }


    line += c;


    if (line.length() >= WIKI_CHARS_PER_LINE) {

      if (currentLine == targetLine)
        return line;

      currentLine++;

      line = "";
    }
  }


  if (currentLine == targetLine)
    return line;


  return "";
}

// ============================================================
// WIKI LIBRARY
// ============================================================

void scanWikiLibrary() {

  wikiLibraryCount = 0;

  if (!SD.exists("/wiki"))
    SD.mkdir("/wiki");


  File root =
    SD.open("/wiki");


  if (!root || !root.isDirectory()) {

    if (root)
      root.close();

    return;
  }


  File entry =
    root.openNextFile();


  while (
    entry &&
    wikiLibraryCount < WIKI_LIBRARY_MAX
  ) {

    if (!entry.isDirectory()) {

      String name =
        entry.name();

      int slash =
        name.lastIndexOf('/');

      if (slash >= 0)
        name =
          name.substring(
            slash + 1
          );


      wikiLibraryNames[
        wikiLibraryCount
      ] = name;


      String path = "/wiki/";

      path += name;


      wikiLibraryPaths[
        wikiLibraryCount
      ] = path;


      wikiLibraryCount++;
    }


    entry.close();

    entry =
      root.openNextFile();
  }


  root.close();
}

void drawWikiLibrary() {

  display.clearDisplay();

  drawHeader("LIBRARY");


  if (wikiLibraryCount == 0) {

    display.setCursor(0, 22);

    display.print(
      "Library empty"
    );

    display.setCursor(0, 56);

    display.print(
      "* back"
    );

    display.display();

    return;
  }


  int start =
    (wikiLibraryIndex / 4) * 4;


  for (int i = 0; i < 4; i++) {

    int index =
      start + i;

    if (index >= wikiLibraryCount)
      break;


    int y =
      17 + i * 10;


    if (index == wikiLibraryIndex) {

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


    String name =
      wikiLibraryNames[index];


    // Remove .txt
    if (name.endsWith(".txt"))
      name.remove(
        name.length() - 4
      );


    if (name.length() > 18)
      name =
        name.substring(0, 18);


    display.setCursor(
      2,
      y
    );


    display.print(
      index == wikiLibraryIndex
        ? "> "
        : "  "
    );

    display.print(
      name
    );


    display.setTextColor(
      SSD1306_WHITE
    );
  }


  display.setCursor(
    0,
    56
  );

  display.print(
    "U/D select  D open"
  );


  display.display();
}


void handleWikiLibrary() {

  drawWikiLibrary();


  int vy =
    joyVertical();


  if (
    vy < 0 &&
    wikiLibraryCount > 0
  ) {

    wikiLibraryIndex--;

    if (wikiLibraryIndex < 0)
      wikiLibraryIndex =
        wikiLibraryCount - 1;
  }


  if (
    vy > 0 &&
    wikiLibraryCount > 0
  ) {

    wikiLibraryIndex++;

    if (
      wikiLibraryIndex >=
      wikiLibraryCount
    ) {

      wikiLibraryIndex = 0;
    }
  }


  char key =
    getKey();


  if (key == 'D') {

    if (wikiLibraryCount > 0) {

      wikiOpenedLibraryPath =
        wikiLibraryPaths[
          wikiLibraryIndex
        ];


      if (
        loadWikiFromLibrary(
          wikiOpenedLibraryPath
        )
      ) {

        wikiPage = 0;
        wikiScroll = 0;

        wikiScreen =
          WIKI_LIBRARY_VIEW;

      } else {

        showMessage(
          "READ ERROR",
          "Cannot open file"
        );
      }
    }

    return;
  }


  if (key == '*') {

    wikiScreen =
      WIKI_MENU;

    return;
  }
}

// ============================================================
// LIBRARY VIEWER
// ============================================================

void drawWikiLibraryView() {

  display.clearDisplay();

  drawHeader("SAVED RESEARCH");


  String text;

  if (wikiPage == 0) {

    text =
      wikiResult;

  } else {

    text =
      wikiSummary;
  }


  int totalLines =
    countWrappedLines(text);


  int maxScroll =
    max(
      0,
      totalLines - WIKI_VISIBLE_LINES
    );


  if (wikiScroll > maxScroll)
    wikiScroll = maxScroll;


  for (int i = 0; i < WIKI_VISIBLE_LINES; i++) {

    int lineIndex =
      wikiScroll + i;

    if (lineIndex >= totalLines)
      break;


    String line =
      getWrappedLine(
        text,
        lineIndex
      );


    display.setCursor(
      0,
      14 + i * 8
    );

    display.print(line);
  }


  display.setCursor(
    0,
    56
  );

  display.print(
    "U/D scroll L/R page"
  );


  display.setCursor(
    104,
    0
  );

  display.print("P");

  display.print(
    wikiPage + 1
  );

  display.print("/2");


  display.display();
}


void handleWikiLibraryView() {

  drawWikiLibraryView();


  int vy =
    joyVertical();


  if (vy != 0) {

    String text =
      wikiPage == 0
        ? wikiResult
        : wikiSummary;


    int totalLines =
      countWrappedLines(text);


    int maxScroll =
      max(
        0,
        totalLines - WIKI_VISIBLE_LINES
      );


    wikiScroll =
      changeScroll(
        wikiScroll,
        maxScroll,
        vy
      );
  }


  int hx =
    joyHorizontal();


  if (hx != 0) {

    wikiPage =
      changePage(
        wikiPage,
        WIKI_PAGE_COUNT,
        hx
      );

    wikiScroll = 0;
  }


  char key =
    getKey();


  if (key == '*') {

    wikiPage = 0;
    wikiScroll = 0;

    wikiScreen =
      WIKI_LIBRARY;

    return;
  }
}

// ============================================================
// SAVE WIKI RESULT
// ============================================================

String sanitizeFilename(String text) {

  String result = "";

  for (int i = 0; i < text.length(); i++) {

    char c = text[i];


    if (
      (c >= 'a' && c <= 'z') ||
      (c >= 'A' && c <= 'Z') ||
      (c >= '0' && c <= '9') ||
      c == '-' ||
      c == '_'
    ) {

      result += c;

    } else if (c == ' ') {

      result += '_';
    }
  }


  if (result.length() == 0)
    result = "research";


  if (result.length() > 30)
    result =
      result.substring(0, 30);


  return result;
}


bool saveWikiToLibrary() {

  if (!SD.begin(SD_CS, sdSPI))
    return false;


  if (!SD.exists("/wiki"))
    SD.mkdir("/wiki");


  String base =
    sanitizeFilename(
      wikiQuery
    );


  String path =
    "/wiki/" +
    base +
    ".txt";


  // Avoid overwriting an existing entry.
  int number = 2;

  while (SD.exists(path)) {

    path =
      "/wiki/" +
      base +
      "_" +
      String(number) +
      ".txt";

    number++;

    if (number > 99)
      return false;
  }


  File f =
    SD.open(
      path,
      FILE_WRITE
    );


  if (!f)
    return false;


  f.println(
    "QUERY"
  );

  f.println(
    wikiQuery
  );

  f.println();


  f.println(
    "TAVILY"
  );

  f.println(
    wikiResult
  );

  f.println();


  f.println(
    "WIKIPEDIA"
  );

  f.println(
    wikiTitle
  );

  f.println();


  f.println(
    wikiSummary
  );

  f.println();


  f.println(
    "WIKIPEDIA_URL"
  );

  f.println(
    wikiURL
  );


  f.close();


  return true;
}

// ============================================================
// LOAD WIKI LIBRARY FILE
// ============================================================

bool loadWikiFromLibrary(String path) {

  File f =
    SD.open(path);


  if (!f)
    return false;


  wikiQuery = "";
  wikiResult = "";
  wikiTitle = "";
  wikiSummary = "";
  wikiURL = "";


  String section = "";


  while (f.available()) {

    String line =
      f.readStringUntil('\n');

    line.trim();


    if (line == "QUERY") {

      section = "QUERY";
      continue;
    }


    if (line == "TAVILY") {

      section = "TAVILY";
      continue;
    }


    if (line == "WIKIPEDIA") {

      section = "WIKIPEDIA";
      continue;
    }


    if (line == "WIKIPEDIA_URL") {

      section = "URL";
      continue;
    }


    if (line.length() == 0)
      continue;


    if (section == "QUERY") {

      if (wikiQuery.length() == 0)
        wikiQuery = line;

    } else if (section == "TAVILY") {

      if (wikiResult.length() > 0)
        wikiResult += "\n";

      wikiResult += line;

    } else if (section == "WIKIPEDIA") {

      if (wikiTitle.length() == 0) {

        wikiTitle = line;

      } else {

        if (wikiSummary.length() > 0)
          wikiSummary += "\n";

        wikiSummary += line;
      }

    } else if (section == "URL") {

      wikiURL = line;
    }
  }


  f.close();


  return (
    wikiQuery.length() > 0
  );
}

// ============================================================
// RESET WIKIREADER
// ============================================================

void resetWikiReader() {

  wikiScreen = WIKI_MENU;

  wikiQuery = "";
  wikiResult = "";

  wikiTitle = "";
  wikiSummary = "";
  wikiURL = "";

  wikiCapsOn = false;

  wikiPage = 0;
  wikiScroll = 0;

  wikiOpenedLibraryPath = "";

  wikiLibraryIndex = 0;
}

// ============================================================
// CENTRAL WIKIREADER
// ============================================================

void handleWikiReader() {

  switch (wikiScreen) {

    case WIKI_MENU:
      handleWikiMenu();
      break;

    case WIKI_SEARCH:
      handleWikiSearch();
      break;

    case WIKI_RESULT:
      handleWikiResult();
      break;

    case WIKI_LIBRARY:
      handleWikiLibrary();
      break;

    case WIKI_LIBRARY_VIEW:
      handleWikiLibraryView();
      break;
  }
}


// ============================================================
// CALENDAR
// ============================================================

void handleCalendar() {

  DateTime now = rtc.now();

  display.clearDisplay();

  drawHeader("CALENDAR");

  display.setTextSize(2);

  char date[20];

  sprintf(
    date,
    "%02d/%02d/%04d",
    now.day(),
    now.month(),
    now.year()
  );

  printCentered(
    String(date),
    18
  );

  display.setTextSize(1);

  const char* days[] = {

    "Sunday",
    "Monday",
    "Tuesday",
    "Wednesday",
    "Thursday",
    "Friday",
    "Saturday"

  };

  printCentered(
    days[now.dayOfTheWeek()],
    38
  );


  // ----------------------------------------------------------
  // SCHEDULE
  // ----------------------------------------------------------

  if (SD.exists("/schedule.txt")) {

    File f = SD.open("/schedule.txt");

    if (f) {

      String line = f.readStringUntil('\n');

      line.trim();

      display.setCursor(2, 51);

      display.print(
        "Next: "
      );

      display.print(
        line.substring(0, 18)
      );

      f.close();
    }

  } else {

    display.setCursor(2, 51);

    display.print(
      "No schedule.txt"
    );
  }


  display.display();


  char key = getKey();

  if (key == '*') {

    returnHome();
  }
}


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
// WIFI
// ============================================================

// ============================================================
// WIFI STATE
// ============================================================

int wifiIndex = 0;
int wifiCount = 0;
bool wifiScanned = false;

bool wifiEnteringPassword = false;
bool wifiCapsOn = false;

String wifiPassword = "";
String wifiTargetSSID = "";

bool wifiChoosingPassword = false;
int wifiPasswordIndex = 0;

// ============================================================
// WIFI PASSWORD PRESETS
// ============================================================

const char* wifiPresetPasswords[] = {

  "RedmiNEWPHONE2025",
  "RuangBelajar"

};

const int WIFI_PRESET_COUNT =
  sizeof(wifiPresetPasswords) /
  sizeof(wifiPresetPasswords[0]);

void connectToSelectedWiFi() {

  display.clearDisplay();

  drawHeader("WIFI");

  display.setCursor(0, 22);
  display.print("Connecting to:");

  display.setCursor(0, 34);

  String displaySSID = wifiTargetSSID;

  if (displaySSID.length() > 20)
    displaySSID =
      displaySSID.substring(0, 20);

  display.print(displaySSID);

  display.display();


  WiFi.begin(
    wifiTargetSSID.c_str(),
    wifiPassword.c_str()
  );


  unsigned long start = millis();

  while (
    WiFi.status() != WL_CONNECTED &&
    millis() - start < 8000
  ) {

    delay(200);
  }


  if (WiFi.status() == WL_CONNECTED) {

    showMessage(
      "CONNECTED",
      wifiTargetSSID
    );

  } else {

    showMessage(
      "CONNECT FAILED",
      "Check password"
    );
  }

  wifiPassword = "";
}



void handleWiFi() {

  // ==========================================================
// PASSWORD METHOD SELECTION
// ==========================================================

if (wifiChoosingPassword) {

  display.clearDisplay();

  drawHeader("PASSWORD");

  display.setCursor(0, 17);
  display.print("Network:");

  String ssid = wifiTargetSSID;

  if (ssid.length() > 20)
    ssid = ssid.substring(0, 20);

  display.setCursor(0, 27);
  display.print(ssid);

  // --------------------------------------------------------
  // OPTIONS
  // --------------------------------------------------------

  for (int i = 0; i <= WIFI_PRESET_COUNT; i++) {

    int y = 37 + i * 7;

    if (wifiPasswordIndex == i) {

      display.fillRect(
        0,
        y - 1,
        128,
        8,
        SSD1306_WHITE
      );

      display.setTextColor(SSD1306_BLACK);
    }

    display.setCursor(0, y);

    display.print("> ");

    if (i == 0) {

      display.print("Enter password");

    } else {

      display.print("Preset ");
      display.print(i);
    }

    display.setTextColor(SSD1306_WHITE);
  }

  display.display();

  // --------------------------------------------------------
  // NAVIGATION
  // --------------------------------------------------------

  int vy = joyVertical();

  if (vy < 0) {

    wifiPasswordIndex--;

    if (wifiPasswordIndex < 0)
      wifiPasswordIndex = WIFI_PRESET_COUNT;
  }

  if (vy > 0) {

    wifiPasswordIndex++;

    if (wifiPasswordIndex > WIFI_PRESET_COUNT)
      wifiPasswordIndex = 0;
  }

  char key = getKey();

  // --------------------------------------------------------
  // SELECT
  // --------------------------------------------------------

  if (key == 'D') {

    // Manual password
    if (wifiPasswordIndex == 0) {

      wifiPassword = "";
      wifiCapsOn = false;

      wifiChoosingPassword = false;
      wifiEnteringPassword = true;

      return;
    }

    // Preset password
    wifiPassword =
      wifiPresetPasswords[wifiPasswordIndex - 1];

    wifiChoosingPassword = false;

    connectToSelectedWiFi();

    return;
  }

  // --------------------------------------------------------
  // BACK
  // --------------------------------------------------------

  if (key == '*') {

    wifiChoosingPassword = false;

    return;
  }

  return;
}
  // ----------------------------------------------------------
  // PASSWORD ENTRY
  // ----------------------------------------------------------

  if (wifiEnteringPassword) {

    drawT9Input(
      wifiTargetSSID,
      wifiPassword,
      wifiCapsOn
    );

    char key = keypad.getKey();

    if (!key) {
      if (buttonPressed(BUTTON_1)) key = 'D';
      else if (buttonPressed(BUTTON_2)) key = '*';
    }


    // --------------------------------------------------------
    // CANCEL
    // --------------------------------------------------------

    if (key == '*') {

      wifiEnteringPassword = false;
      wifiPassword = "";

      return;
    }


    // --------------------------------------------------------
    // CAPS
    // --------------------------------------------------------

    if (key == '#') {

      wifiCapsOn = !wifiCapsOn;

      return;
    }


    // --------------------------------------------------------
    // BACKSPACE
    // --------------------------------------------------------

    if (key == 'C') {

      if (wifiPassword.length() > 0) {

        wifiPassword.remove(
          wifiPassword.length() - 1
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
        wifiPassword,
        wifiCapsOn
      );

      return;
    }


    // --------------------------------------------------------
    // CONNECT
    // --------------------------------------------------------

    if (key == 'D') {

      connectToSelectedWiFi();


      wifiEnteringPassword = false;

      // Keep the existing scan results.
      // We do NOT automatically rescan here.
      return;
    }

    return;
  }


  // ==========================================================
  // WIFI LIST
  // ==========================================================

  // ----------------------------------------------------------
  // FIRST ENTRY -> SCAN ONCE
  // ----------------------------------------------------------

  if (!wifiScanned) {

    display.clearDisplay();

    drawHeader("WIFI");

    display.setCursor(
      0,
      20
    );

    display.print(
      "Scanning..."
    );

    display.display();


    // Remove old scan results first.
    WiFi.scanDelete();


    wifiCount =
      WiFi.scanNetworks(
        false,   // synchronous
        true     // show hidden networks
      );


    wifiIndex = 0;

    wifiScanned = true;
  }


  // ----------------------------------------------------------
  // DRAW WIFI LIST
  // ----------------------------------------------------------

  display.clearDisplay();

  drawHeader("WIFI");


  if (wifiCount <= 0) {

    display.setCursor(
      0,
      20
    );

    display.print(
      "No networks"
    );

    display.setCursor(
      0,
      42
    );

    display.print(
      "C = rescan"
    );

  } else {

    // Show up to 4 networks.
    // Four rows leave room for the footer.

    int start =
      (wifiIndex / 4) * 4;


    for (
      int i = 0;
      i < 4;
      i++
    ) {

      int index =
        start + i;


      if (index >= wifiCount)
        break;


      int y =
        17 + i * 10;


      // ------------------------------------------------------
      // SELECTION HIGHLIGHT
      // ------------------------------------------------------

      if (index == wifiIndex) {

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


      // ------------------------------------------------------
      // SSID
      // ------------------------------------------------------

      String ssid =
        WiFi.SSID(index);

      if (ssid.length() == 0)
        ssid = "<hidden>";


      // Leave room on the right for signal meter.
      if (ssid.length() > 13)
        ssid =
          ssid.substring(0, 13);


      display.setCursor(
        0,
        y
      );

      display.print(
        index == wifiIndex
          ? "> "
          : "  "
      );

      display.print(
        ssid
      );


      // ------------------------------------------------------
      // SIGNAL STRENGTH
      // ------------------------------------------------------

      int rssi =
        WiFi.RSSI(index);


      // Convert RSSI into 0-4 bars.
      int bars = 0;

      if (rssi >= -55)
        bars = 4;

      else if (rssi >= -67)
        bars = 3;

      else if (rssi >= -75)
        bars = 2;

      else if (rssi >= -85)
        bars = 1;

      else
        bars = 0;


      // Four tiny bars on the right.
      // x positions: 105, 111, 117, 123

      for (
        int b = 0;
        b < 4;
        b++
      ) {

        int barHeight =
          2 + b * 2;

        int barX =
          105 + b * 6;

        int barY =
          y + 7 - barHeight;


        if (b < bars) {

          display.fillRect(
            barX,
            barY,
            4,
            barHeight,
            SSD1306_WHITE
          );

        } else {

          display.drawRect(
            barX,
            barY,
            4,
            barHeight,
            SSD1306_WHITE
          );
        }
      }


      // Restore normal text color.
      display.setTextColor(
        SSD1306_WHITE
      );
    }
  }


  // ----------------------------------------------------------
  // FOOTER
  // ----------------------------------------------------------

  display.setCursor(
    0,
    57
  );

  if (wifiCount > 0) {

    display.print(
      "U/D select D=connect"
    );

  } else {

    display.print(
      "C=rescan *=back"
    );
  }


  display.display();


  // ==========================================================
  // JOYSTICK NAVIGATION
  // ==========================================================

  int vy =
    joyVertical();


  if (
    vy < 0 &&
    wifiCount > 0
  ) {

    wifiIndex--;

    if (wifiIndex < 0)
      wifiIndex =
        wifiCount - 1;
  }


  if (
    vy > 0 &&
    wifiCount > 0
  ) {

    wifiIndex++;

    if (
      wifiIndex >= wifiCount
    ) {

      wifiIndex = 0;
    }
  }


  // ==========================================================
  // KEYS
  // ==========================================================

  char key =
    getKey();


  // ----------------------------------------------------------
  // RESCAN
  // ----------------------------------------------------------

  if (key == 'C') {

    WiFi.scanDelete();

    wifiIndex = 0;
    wifiCount = 0;

    wifiScanned = false;

    return;
  }


  // ----------------------------------------------------------
  // BACK
  // ----------------------------------------------------------

  if (key == '*') {

    WiFi.scanDelete();

    wifiIndex = 0;
    wifiCount = 0;

    wifiScanned = false;

    returnHome();

    return;
  }


  // ----------------------------------------------------------
  // SELECT NETWORK
  // ----------------------------------------------------------

  if (
    key == 'D' &&
    wifiCount > 0 &&
    wifiIndex < wifiCount
  ) {

    String ssid =
      WiFi.SSID(wifiIndex);


    // Hidden networks don't have an SSID
    // that we can automatically connect to.
    if (ssid.length() == 0) {

      showMessage(
        "HIDDEN NETWORK",
        "Not supported"
      );

      return;
    }


    wifiTargetSSID = ssid;

    wifiPassword = "";

    wifiCapsOn = false;

    wifiPasswordIndex = 0;
    wifiChoosingPassword = true;

    t9ScrollOffset = 0;
    lastT9Key = 0;
    t9Index = 0;
    lastT9Time = 0;

    return;
  }
}


// ============================================================
// SYSTEM INFORMATION
// ============================================================

void handleSystem() {

  static int page = 0;

  display.clearDisplay();

  drawHeader("SYSTEM");


  if (page == 0) {

    display.setCursor(0, 17);

    display.print(
      "Chip: ESP32"
    );

    display.setCursor(0, 27);

    display.print(
      "CPU: "
    );

    display.print(
      ESP.getCpuFreqMHz()
    );

    display.print(
      " MHz"
    );

    display.setCursor(0, 37);

    display.print(
      "Heap: "
    );

    display.print(
      ESP.getFreeHeap()
    );

    display.setCursor(0, 47);

    display.print(
      "Flash: "
    );

    display.print(
      ESP.getFlashChipSize()
    );

    display.print(
      " B"
    );

  }


  if (page == 1) {

    display.setCursor(0, 17);

    display.print(
      "Uptime:"
    );

    unsigned long sec =
      millis() / 1000;

    unsigned long min =
      sec / 60;

    unsigned long hr =
      min / 60;

    sec %= 60;

    min %= 60;

    display.setCursor(
      0,
      30
    );

    display.print(
      hr
    );

    display.print(
      "h "
    );

    display.print(
      min
    );

    display.print(
      "m "
    );

    display.print(
      sec
    );

    display.print(
      "s"
    );
  }


  if (page == 2) {

    display.setCursor(0, 17);

    display.print(
      "RTC Temp:"
    );

    display.setCursor(
      0,
      30
    );

    display.print(
      rtc.getTemperature()
    );

    display.print(
      " C"
    );
  }


  if (page == 3) {

    display.setCursor(
      0,
      17
    );

    display.print(
      "SD:"
    );

    if (SD.cardType() == CARD_NONE) {

      display.setCursor(
        0,
        30
      );

      display.print(
        "Not detected"
      );

    } else {

      display.setCursor(
        0,
        30
      );

      display.print(
        "Detected"
      );
    }
  }


  display.setCursor(
    0,
    56
  );

  display.print(
    "L/R page  2 back"
  );

  display.display();


  int hx = joyHorizontal();

  if (hx < 0) {

    page--;

    if (page < 0)
      page = 3;
  }

  if (hx > 0) {

    page++;

    if (page > 3)
      page = 0;
  }


  if (getKey() == '*') {

    page = 0;

    returnHome();
  }
}


// ============================================================
// DIAGNOSTICS
// ============================================================

void handleDiagnostics() {

  static int page = 0;
  static char lastKeyPressed = 0;

  display.clearDisplay();

  drawHeader("DIAGNOSTICS");


  if (page == 0) {

    display.setCursor(0, 17);
    display.print("I2C SCANNER");

    display.setCursor(0, 27);
    display.print("1 = scan  2 = back");

    display.setCursor(0, 37);
    display.print("Expect OLED 0x3C");

    display.setCursor(0, 47);
    display.print("Expect RTC  0x68");
  }


  if (page == 1) {

    display.setCursor(0, 17);
    display.print("BUTTON TEST");

    display.setCursor(0, 29);
    display.print("B1(sel): ");
    display.print(
      digitalRead(BUTTON_1)
        ? "HIGH"
        : "LOW"
    );

    display.setCursor(0, 41);
    display.print("B2(bck): ");
    display.print(
      digitalRead(BUTTON_2)
        ? "HIGH"
        : "LOW"
    );
  }


  if (page == 2) {

    display.setCursor(0, 17);
    display.print("KEYPAD / JOYSTICK");

    display.setCursor(0, 29);
    display.print("Key: ");
    display.print(lastKeyPressed ? String(lastKeyPressed) : String("-"));

    display.setCursor(0, 41);
    display.print("X:");
    display.print(analogRead(JOY_X_PIN));
    display.print(" Y:");
    display.print(analogRead(JOY_Y_PIN));
  }


  display.setCursor(
    0,
    56
  );

  display.print(
    "L/R page  2 back"
  );

  display.display();


  char key = keypad.getKey();

  bool b1 = false;
  bool b2 = false;

  if (!key) {

    if (buttonPressed(BUTTON_1)) { key = 'D'; b1 = true; }
    else if (buttonPressed(BUTTON_2)) { key = '*'; b2 = true; }
  }

  if (key) {

    lastKeyPressed = b1 ? '1' : (b2 ? '2' : key);

    Serial.print(
      "Key: "
    );

    Serial.println(
      key
    );

    if (page == 0 && key == 'D') {

      scanI2C();
    }

    if (key == '*') {

      page = 0;

      returnHome();
    }
  }


  int hx = joyHorizontal();

  if (hx < 0) {

    page--;

    if (page < 0)
      page = 2;
  }

  if (hx > 0) {

    page++;

    if (page > 2)
      page = 0;
  }
}


// ============================================================
// I2C SCANNER
// ============================================================

void scanI2C() {

  display.clearDisplay();

  drawHeader("I2C SCAN");

  int found = 0;

  for (
    byte address = 1;
    address < 127;
    address++
  ) {

    Wire.beginTransmission(
      address
    );

    byte error =
      Wire.endTransmission();


    if (error == 0) {

      display.setCursor(
        0,
        18 + found * 9
      );

      display.print(
        "Found 0x"
      );

      if (address < 16)
        display.print("0");

      display.print(
        address,
        HEX
      );

      found++;

      if (found >= 5)
        break;
    }
  }


  if (found == 0) {

    display.setCursor(
      0,
      25
    );

    display.println(
      "Nothing found"
    );
  }


  display.display();

  delay(1500);
}


// ============================================================
// CALCULATOR
// ============================================================

void handleCalculator() {

  display.clearDisplay();

  drawHeader("CALCULATOR");


  display.setCursor(
    0,
    17
  );

  display.println(
    calcInput
  );

  display.setCursor(
    0,
    27
  );

  display.println(
    calcResult
  );


  display.setCursor(
    0,
    40
  );

  display.println(
    "0-9 number"
  );

  display.println(
    "A +   B -"
  );

  display.println(
    "C clear  1 ="
  );


  display.display();


  char key =
    getKey();


  if (
    key >= '0' &&
    key <= '9'
  ) {

    calcInput += key;
  }


  if (key == 'A') {

    calcInput += "+";
  }


  if (key == 'B') {

    calcInput += "-";
  }


  if (key == 'C') {

    calcInput = "";

    calcResult = "";
  }


  if (key == 'D') {

    calculateExpression();
  }


  if (key == '*') {

    calcInput = "";

    calcResult = "";

    returnHome();
  }
}


// ============================================================
// BASIC CALCULATOR
// ============================================================

void calculateExpression() {

  int plus =
    calcInput.indexOf('+');

  int minus =
    calcInput.indexOf('-');


  int op = -1;

  char operation = 0;


  if (plus >= 0) {

    op = plus;

    operation = '+';
  }


  if (
    minus >= 0 &&
    (op < 0 || minus < op)
  ) {

    op = minus;

    operation = '-';
  }


  if (op < 0) {

    calcResult =
      calcInput;

    return;
  }


  float a =
    calcInput.substring(
      0,
      op
    ).toFloat();

  float b =
    calcInput.substring(
      op + 1
    ).toFloat();


  float result = 0;


  if (operation == '+')
    result = a + b;

  if (operation == '-')
    result = a - b;


  calcResult =
    String(result, 2);
}


// ============================================================
// SNAKE (joystick-controlled)
// ============================================================

void resetSnake() {

  snakeLength = 3;

  snakeDX = 1;
  snakeDY = 0;

  snakeGameOver = false;

  snakeScore = 0;


  for (
    int i = 0;
    i < snakeLength;
    i++
  ) {

    // Must stay a multiple of 4: the snake moves in steps of 4
    // and food always spawns on a multiple of 4, so a
    // misaligned start (e.g. 50) means the head can never land
    // exactly on the food -- it'll pass right through it.
    snakeX[i] =
      48 - i * 4;

    snakeY[i] =
      32;
  }


  spawnFood();
}


void spawnFood() {

  foodX =
    random(
      3,
      31
    ) * 4;

  foodY =
    random(
      4,
      15
    ) * 4;
}


void moveSnake() {

  if (snakeGameOver)
    return;


  for (
    int i = snakeLength - 1;
    i > 0;
    i--
  ) {

    snakeX[i] =
      snakeX[i - 1];

    snakeY[i] =
      snakeY[i - 1];
  }


  snakeX[0] +=
    snakeDX * 4;

  snakeY[0] +=
    snakeDY * 4;


  // Screen boundaries.
  // Top bound nudged to 10 so the snake never visually
  // touches/overlaps the header divider line.

  if (
    snakeX[0] < 0 ||
    snakeX[0] >= 128 ||
    snakeY[0] < 10 ||
    snakeY[0] >= 64
  ) {

    snakeGameOver = true;

    return;
  }


  // Self collision

  for (
    int i = 1;
    i < snakeLength;
    i++
  ) {

    if (
      snakeX[0] ==
      snakeX[i] &&

      snakeY[0] ==
      snakeY[i]
    ) {

      snakeGameOver = true;

      return;
    }
  }


  // Food

  if (
    snakeX[0] == foodX &&
    snakeY[0] == foodY
  ) {

    if (
      snakeLength <
      SNAKE_MAX
    ) {

      snakeLength++;
    }

    snakeScore++;

    spawnFood();
  }
}


void drawSnake() {

  display.clearDisplay();

  drawHeader(
    "SNAKE"
  );


  for (
    int i = 0;
    i < snakeLength;
    i++
  ) {

    display.fillRect(
      snakeX[i],
      snakeY[i],
      4,
      4,
      SSD1306_WHITE
    );
  }


  display.fillRect(
    foodX,
    foodY,
    4,
    4,
    SSD1306_WHITE
  );


  display.setCursor(
    100,
    0
  );

  display.print(
    snakeScore
  );


  if (snakeGameOver) {

    display.fillRect(
      20,
      24,
      88,
      20,
      SSD1306_BLACK
    );

    display.drawRect(
      20,
      24,
      88,
      20,
      SSD1306_WHITE
    );

    display.setCursor(
      32,
      30
    );

    display.print(
      "GAME OVER"
    );

    display.setCursor(
      26,
      38
    );

    display.print(
      "1 = restart"
    );
  }


  display.display();
}


void handleSnake() {

  char key = getKey();


  if (snakeGameOver) {

    drawSnake();

    if (key == 'D') {

      resetSnake();
    }

    if (key == '*') {

      returnHome();
    }

    return;
  }


  // ----------------------------------------------------------
  // JOYSTICK CONTROLS
  // ----------------------------------------------------------

  JoyDir d = readJoystickDirection();

  if (d.up && snakeDY != 1) {
    snakeDX = 0;
    snakeDY = -1;
  }

  if (d.down && snakeDY != -1) {
    snakeDX = 0;
    snakeDY = 1;
  }

  if (d.left && snakeDX != 1) {
    snakeDX = -1;
    snakeDY = 0;
  }

  if (d.right && snakeDX != -1) {
    snakeDX = 1;
    snakeDY = 0;
  }


  if (key == '*') {

    returnHome();

    return;
  }


  if (
    millis() -
    lastSnakeMove >
    120
  ) {

    moveSnake();

    lastSnakeMove =
      millis();
  }


  drawSnake();
}


// ============================================================
// PONG (joystick paddle, single player vs wall)
// ============================================================

void resetPong() {

  pongBallX = 64;
  pongBallY = 30;

  pongBallDX = 2;
  pongBallDY = 2;

  pongPaddleY = 24;

  pongScore = 0;

  pongGameOver = false;
}


void movePongBall() {

  if (pongGameOver) return;

  pongBallX += pongBallDX;
  pongBallY += pongBallDY;

  if (pongBallY <= 10 || pongBallY >= 61) {
    pongBallDY = -pongBallDY;
  }

  if (pongBallX <= 0) {
    pongBallDX = -pongBallDX;
  }

  if (pongBallX >= 119) {

    if (
      pongBallY >= pongPaddleY &&
      pongBallY <= pongPaddleY + 16
    ) {

      pongBallDX = -pongBallDX;

      pongScore++;

    } else if (pongBallX >= 128) {

      pongGameOver = true;
    }
  }
}


void drawPong() {

  display.clearDisplay();

  drawHeader("PONG");

  display.fillRect(122, pongPaddleY, 4, 16, SSD1306_WHITE);

  display.fillRect(pongBallX, pongBallY, 3, 3, SSD1306_WHITE);

  display.setCursor(100, 0);
  display.print(pongScore);

  if (pongGameOver) {

    display.fillRect(20, 24, 88, 20, SSD1306_BLACK);
    display.drawRect(20, 24, 88, 20, SSD1306_WHITE);

    display.setCursor(32, 30);
    display.print("GAME OVER");

    display.setCursor(26, 38);
    display.print("1 = restart");
  }

  display.display();
}


void handlePong() {

  char key = getKey();

  if (pongGameOver) {

    drawPong();

    if (key == 'D') resetPong();
    if (key == '*') returnHome();

    return;
  }


  // Direct positional control -- more responsive than the
  // debounced menu joyVertical(), which suits a paddle better.
  int raw = analogRead(JOY_Y_PIN);

  if (JOY_INVERT_Y) raw = 4095 - raw;

  pongPaddleY = map(raw, 0, 4095, 10, 64 - 16);

  if (pongPaddleY < 10) pongPaddleY = 10;
  if (pongPaddleY > 48) pongPaddleY = 48;


  if (key == '*') {

    returnHome();

    return;
  }


  if (millis() - lastPongMove > 40) {

    movePongBall();

    lastPongMove = millis();
  }


  drawPong();
}


// ============================================================
// FLAPPY (button-controlled)
// ============================================================

void resetFlappy() {

  flapY = 30;
  flapVel = 0;

  pipeX = 128;
  pipeGapY = random(15, 40);

  flapScore = 0;

  flapGameOver = false;
}


void moveFlappy() {

  if (flapGameOver) return;

  flapVel += 1;

  if (flapVel > 4) flapVel = 4;

  flapY += flapVel;

  pipeX -= 3;

  if (pipeX < -6) {

    pipeX = 128;

    pipeGapY = random(15, 40);

    flapScore++;
  }

  bool inPipeX = (pipeX < 20 && pipeX > 6);
  bool inGap =
    (flapY > pipeGapY && flapY + 4 < pipeGapY + 18);

  if (inPipeX && !inGap) {
    flapGameOver = true;
  }

  if (flapY < 10 || flapY > 60) {
    flapGameOver = true;
  }
}


void drawFlappy() {

  display.clearDisplay();

  drawHeader("FLAPPY");

  display.fillRect(12, flapY, 4, 4, SSD1306_WHITE);

  display.fillRect(pipeX, 10, 4, pipeGapY - 10, SSD1306_WHITE);
  display.fillRect(
    pipeX,
    pipeGapY + 18,
    4,
    64 - (pipeGapY + 18),
    SSD1306_WHITE
  );

  display.setCursor(100, 0);
  display.print(flapScore);

  if (flapGameOver) {

    display.fillRect(20, 24, 88, 20, SSD1306_BLACK);
    display.drawRect(20, 24, 88, 20, SSD1306_WHITE);

    display.setCursor(32, 30);
    display.print("GAME OVER");

    display.setCursor(26, 38);
    display.print("1 = restart");
  }

  display.display();
}


void handleFlappy() {

  char key = getKey();

  if (flapGameOver) {

    drawFlappy();

    if (key == 'D') resetFlappy();
    if (key == '*') returnHome();

    return;
  }


  if (key == 'D') {

    flapVel = -4;   // flap
  }

  if (key == '*') {

    returnHome();

    return;
  }


  if (millis() - lastFlapMove > 60) {

    moveFlappy();

    lastFlapMove = millis();
  }


  drawFlappy();
}


// ============================================================
// CLOCK SETTINGS
// ============================================================

void handleClockSettings() {

  static bool editing = false;

  static String input = "";


  display.clearDisplay();

  drawHeader(
    "CLOCK SET"
  );


  if (!editing) {

    display.setCursor(
      0,
      20
    );

    display.println(
      "1 = set time"
    );

    display.println();

    display.println(
      "Format:"
    );

    display.println(
      "HHMMSS"
    );

    display.display();


    char key =
      getKey();


    if (key == 'D') {

      editing = true;

      input = "";
    }


    if (key == '*') {

      returnHome();
    }

    return;
  }


  display.setCursor(
    0,
    20
  );

  display.println(
    "Enter HHMMSS:"
  );

  display.setCursor(
    0,
    35
  );

  display.println(
    input
  );

  display.setCursor(
    0,
    50
  );

  display.print(
    "C=del 1=ok 2=cancel"
  );

  display.display();


  char key = keypad.getKey();

  if (!key) {
    if (buttonPressed(BUTTON_1)) key = 'D';
    else if (buttonPressed(BUTTON_2)) key = '*';
  }


  if (
    key >= '0' &&
    key <= '9'
  ) {

    if (input.length() < 6)
      input += key;
  }


  if (key == 'C') {

    if (input.length() > 0) {
      input.remove(input.length() - 1);
    }
  }


  if (key == '*') {

    editing = false;

    input = "";

    return;
  }


  if (
    key == 'D' &&
    input.length() == 6
  ) {

    int h =
      input.substring(
        0,
        2
      ).toInt();

    int m =
      input.substring(
        2,
        4
      ).toInt();

    int s =
      input.substring(
        4,
        6
      ).toInt();


    DateTime now =
      rtc.now();


    if (
      h < 24 &&
      m < 60 &&
      s < 60
    ) {

      rtc.adjust(
        DateTime(
          now.year(),
          now.month(),
          now.day(),
          h,
          m,
          s
        )
      );

      showMessage(
        "CLOCK UPDATED",
        ""
      );
    }


    editing = false;

    input = "";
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


int getT9MaxScroll(const String &text) {

  int textWidth = getTextPixelWidth(text);

  return max(
    0,
    textWidth - T9_TEXT_WIDTH
  );
}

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

// ============================================================
// T9 INPUT DRAW
// ============================================================

void drawT9Input(
  String title,
  String text,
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

T9Action handleT9Input(
  String &target,
  bool &capsOn
) {

  // ----------------------------------------------------------
  // HORIZONTAL SCROLL
  // ----------------------------------------------------------

  handleT9HorizontalScroll(target);


  char key = getKey();

  if (!key)
    return T9_NONE;


  // ----------------------------------------------------------
  // CANCEL
  // ----------------------------------------------------------

  if (key == '*') {

    return T9_CANCEL;
  }


  // ----------------------------------------------------------
  // CONFIRM
  // ----------------------------------------------------------

  if (key == 'D') {

    return T9_CONFIRM;
  }


  // ----------------------------------------------------------
  // CAPS
  // ----------------------------------------------------------

  if (key == '#') {

    capsOn = !capsOn;

    return T9_CHANGED;
  }


  // ----------------------------------------------------------
  // BACKSPACE
  // ----------------------------------------------------------

  if (key == 'C') {

    if (target.length() > 0) {

      target.remove(
        target.length() - 1
      );
    }


    // Recalculate after deletion.
    int maxScroll =
      getT9MaxScroll(target);


    if (t9ScrollOffset > maxScroll)
      t9ScrollOffset = maxScroll;


    return T9_CHANGED;
  }


  // ----------------------------------------------------------
  // T9 INPUT
  // ----------------------------------------------------------

  if (
    key >= '0' &&
    key <= '9'
  ) {

    t9Process(
      key,
      target,
      capsOn
    );


    // --------------------------------------------------------
    // Automatically reveal newest character.
    // --------------------------------------------------------

    t9ScrollOffset =
      getT9MaxScroll(target);


    return T9_CHANGED;
  }


  return T9_NONE;
}



// ============================================================
// RETURN HOME
// ============================================================

void returnHome() {

  currentApp =
    APP_HOME;

  menuIndex = 0;

  currentDirectory =
    "/";

  fileIndex = 0;

  openedFile = "";

  resetWikiReader();
}



// ============================================================
// ESP32 POCKET COMPUTER
// Prototype v2
// ============================================================
//
// HARDWARE
//
// OLED:
//   SDA = 21
//   SCL = 22
//
// RTC:
//   DS3231 on I2C
//
// SD:
//   CS   = 5
//   MOSI = 23
//   MISO = 19
//   SCK  = 18
//
// BUTTONS (no longer used for menu scrolling):
//   B1 = 16   -> SELECT (default)
//   B2 = 17   -> BACK   (default)
//
// JOYSTICK (analog, 2-axis):
//   X = GPIO34 (ADC1_CH6)
//   Y = GPIO35 (ADC1_CH7)
//
//   Pins 34/35 are ADC1 inputs, so they keep working even
//   while WiFi is active (ADC2 pins do not). They are
//   input-only pins, which is fine for an analog joystick.
//
//   Up/Down   -> scroll lists / move selection (fast, responsive)
//   Left/Right-> change page (deliberately less sensitive, so
//                accidental sideways drift doesn't skip pages)
//
//   Y axis is inverted (JOY_INVERT_Y) so pushing the stick up
//   moves the selection up, not down.
//
// KEYPAD:
//
//   D C B A
//   # 9 6 3
//   0 8 5 2
//   * 7 4 1
//
// CONTROLS (default, everywhere)
//
// Joystick Up/Down   = scroll / move selection
// Joystick Left/Right= change page
// B1 (Button 1)      = SELECT / confirm
// B2 (Button 2)      = BACK / cancel
//
// The physical keypad's 'D' and '*' keys still work as
// select/back too (B1/B2 are just aliases for them), and the
// keypad is still used for typing, calculator digits, etc.
//
// TEXT ENTRY (Nokia-style multi-tap / T9)
//
//   2=ABC2  3=DEF3  4=GHI4  5=JKL5
//   6=MNO6  7=PQRS7 8=TUV8  9=WXYZ9
//   0 = space, then 0
//   1 = . , ? ! ' - 1   (punctuation)
//   Press a key repeatedly (within ~0.9s) to cycle its letters.
//   #        = toggle CAPS
//   C        = backspace
//   B1 (D)   = save / confirm
//   B2 (*)   = cancel
//
// ============================================================
