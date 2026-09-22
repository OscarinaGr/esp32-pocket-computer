// #include "wiki_reader.h"

// #include <HTTPClient.h>
// #include <ArduinoJson.h>

// #include "../hardware/display.h"
// #include "../hardware/joystick.h"
// #include "../hardware/keypad.h"

// #include "../core/navigation.h"

// #include "../input/t9.h"

// // ============================================================
// // WIKIREADER
// // ============================================================

// enum WikiScreen {
//   WIKI_MENU,
//   WIKI_SEARCH,
//   WIKI_RESULT,
//   WIKI_LIBRARY,
//   WIKI_LIBRARY_VIEW
// };

// WikiScreen wikiScreen = WIKI_MENU;

// String wikiQuery = "";
// String wikiResult = "";

// String wikiTitle = "";
// String wikiSummary = "";
// String wikiURL = "";

// bool wikiCapsOn = false;

// int wikiPage = 0;
// int wikiScroll = 0;

// const int WIKI_PAGE_COUNT = 2;


// // ------------------------------------------------------------
// // WIKI LIBRARY
// // ------------------------------------------------------------

// #define WIKI_LIBRARY_MAX 20

// String wikiLibraryNames[WIKI_LIBRARY_MAX];
// String wikiLibraryPaths[WIKI_LIBRARY_MAX];

// int wikiLibraryCount = 0;
// int wikiLibraryIndex = 0;

// String wikiOpenedLibraryPath = "";


// // ------------------------------------------------------------
// // WIKI TEXT LAYOUT
// // ------------------------------------------------------------

// const int WIKI_CHARS_PER_LINE = 20;
// const int WIKI_VISIBLE_LINES = 4;




// // ============================================================
// // URL ENCODING
// // ============================================================

// String urlEncode(String text) {

//   String encoded = "";

//   const char *hex = "0123456789ABCDEF";

//   for (int i = 0; i < text.length(); i++) {

//     char c = text[i];

//     if (
//       (c >= 'a' && c <= 'z') ||
//       (c >= 'A' && c <= 'Z') ||
//       (c >= '0' && c <= '9') ||
//       c == '-' ||
//       c == '_' ||
//       c == '.' ||
//       c == '~'
//     ) {

//       encoded += c;

//     } else if (c == ' ') {

//       encoded += "%20";

//     } else {

//       encoded += '%';
//       encoded += hex[(c >> 4) & 0x0F];
//       encoded += hex[c & 0x0F];
//     }
//   }

//   return encoded;
// }

// // ============================================================
// // WIKIPEDIA CROSS-CHECK
// // ============================================================

// bool wikipediaSearch(String query) {

//   wikiTitle = "";
//   wikiSummary = "";
//   wikiURL = "";

//   HTTPClient http;

//   String searchURL =
//     "https://en.wikipedia.org/w/api.php"
//     "?action=query"
//     "&list=search"
//     "&format=json"
//     "&utf8=1"
//     "&srlimit=1"
//     "&srsearch=" +
//     urlEncode(query);

//   http.begin(searchURL);

//   int code = http.GET();

//   if (code != 200) {

//     Serial.print("Wikipedia search HTTP error: ");
//     Serial.println(code);

//     http.end();

//     return false;
//   }

//   String payload = http.getString();

//   http.end();


//   JsonDocument searchDoc;

//   DeserializationError error =
//     deserializeJson(searchDoc, payload);

//   if (error) {

//     Serial.println("Wikipedia search JSON error");

//     return false;
//   }


//   JsonArray results =
//     searchDoc["query"]["search"];

//   if (
//     results.isNull() ||
//     results.size() == 0
//   ) {

//     return false;
//   }


//   String title =
//     results[0]["title"] | "";

//   if (title.length() == 0)
//     return false;


//   // ----------------------------------------------------------
//   // Fetch Wikipedia summary
//   // ----------------------------------------------------------

//   String summaryURL =
//     "https://en.wikipedia.org/api/rest_v1/page/summary/" +
//     urlEncode(title);

//   HTTPClient summaryHTTP;

//   summaryHTTP.begin(summaryURL);

//   int summaryCode =
//     summaryHTTP.GET();

//   if (summaryCode != 200) {

//     Serial.print("Wikipedia summary HTTP error: ");
//     Serial.println(summaryCode);

//     summaryHTTP.end();

//     return false;
//   }

//   String summaryPayload =
//     summaryHTTP.getString();

//   summaryHTTP.end();


//   JsonDocument summaryDoc;

//   error =
//     deserializeJson(
//       summaryDoc,
//       summaryPayload
//     );

//   if (error) {

//     Serial.println(
//       "Wikipedia summary JSON error"
//     );

//     return false;
//   }


//   wikiTitle =
//     summaryDoc["title"] | title;

//   wikiSummary =
//     summaryDoc["extract"] | "";

//   wikiURL =
//     summaryDoc["content_urls"]["desktop"]["page"] | "";


//   return (
//     wikiSummary.length() > 0
//   );
// }

// // ============================================================
// // WIKIREADER
// // ============================================================

// // ============================================================
// // WIKI MENU
// // ============================================================

// void drawWikiMenu() {

//   display.clearDisplay();

//   drawHeader("WIKIREADER");

//   display.setCursor(0, 18);

//   display.print("Search the web or");

//   display.setCursor(0, 28);

//   display.print("read saved research.");


//   static int selected = 0;

//   const char* options[] = {
//     "New Search",
//     "Library"
//   };


//   for (int i = 0; i < 2; i++) {

//     int y = 40 + i * 9;

//     if (i == selected) {

//       display.fillRect(
//         0,
//         y - 1,
//         128,
//         9,
//         SSD1306_WHITE
//       );

//       display.setTextColor(
//         SSD1306_BLACK
//       );
//     }

//     display.setCursor(2, y);

//     display.print(
//       i == selected ? "> " : "  "
//     );

//     display.print(
//       options[i]
//     );

//     display.setTextColor(
//       SSD1306_WHITE
//     );
//   }


//   display.display();


//   int vy = joyVertical();

//   if (vy < 0) {

//     selected--;

//     if (selected < 0)
//       selected = 1;
//   }

//   if (vy > 0) {

//     selected++;

//     if (selected > 1)
//       selected = 0;
//   }


//   char key = getKey();


//   if (key == 'D') {

//     if (selected == 0) {

//       wikiQuery = "";
//       wikiCapsOn = false;

//       resetT9();

//       wikiScreen = WIKI_SEARCH;

//     } else {

//       scanWikiLibrary();

//       wikiLibraryIndex = 0;

//       wikiScreen = WIKI_LIBRARY;
//     }
//   }


//   if (key == '*') {

//     resetWikiReader();

//     returnHome();
//   }
// }


// void handleWikiMenu() {

//   drawWikiMenu();
// }

// // ============================================================
// // WIKI SEARCH
// // ============================================================

// void drawWikiSearch() {

//   drawT9Input(
//     "SEARCH WEB",
//     wikiQuery,
//     wikiCapsOn
//   );
// }


// void handleWikiSearch() {

//   drawWikiSearch();


//   T9Action action =
//     handleT9Input(
//       wikiQuery,
//       wikiCapsOn
//     );


//   if (action == T9_CANCEL) {

//     wikiQuery = "";
//     wikiCapsOn = false;

//     wikiScreen = WIKI_MENU;

//     return;
//   }


//   if (action != T9_CONFIRM)
//     return;


//   if (wikiQuery.length() == 0) {

//     showMessage(
//       "ENTER SEARCH",
//       "Query is empty"
//     );

//     return;
//   }


//   // ----------------------------------------------------------
//   // SEARCHING
//   // ----------------------------------------------------------

//   display.clearDisplay();

//   drawHeader("SEARCHING");

//   display.setCursor(0, 20);

//   display.print(
//     wikiQuery.substring(0, 20)
//   );

//   display.setCursor(0, 34);

//   display.print("Tavily...");

//   display.display();


//   wikiResult =
//     tavilySearch(wikiQuery);


//   display.clearDisplay();

//   drawHeader("SEARCHING");

//   display.setCursor(0, 20);

//   display.print("Wikipedia...");

//   display.display();


//   wikipediaSearch(
//     wikiQuery
//   );


//   wikiPage = 0;
//   wikiScroll = 0;

//   wikiScreen = WIKI_RESULT;
// }

// // ============================================================
// // WIKI RESULT
// // ============================================================

// void drawWikiResult() {

//   display.clearDisplay();

//   drawHeader("WIKIREADER");


//   // ==========================================================
//   // PAGE 1 — TAVILY
//   // ==========================================================

//   if (wikiPage == 0) {

//     display.setCursor(0, 12);

//     display.print("WEB ANSWER");


//     int totalLines =
//       countWrappedLines(wikiResult);

//     int maxScroll =
//       max(
//         0,
//         totalLines - WIKI_VISIBLE_LINES
//       );


//     if (wikiScroll > maxScroll)
//       wikiScroll = maxScroll;


//     for (int i = 0; i < WIKI_VISIBLE_LINES; i++) {

//       int lineIndex =
//         wikiScroll + i;

//       if (lineIndex >= totalLines)
//         break;

//       String line =
//         getWrappedLine(
//           wikiResult,
//           lineIndex
//         );

//       display.setCursor(
//         0,
//         22 + i * 8
//       );

//       display.print(line);
//     }


//     display.setCursor(0, 56);

//     display.print(
//       "Joy: scroll, page A: save"
//     );
//   }


//   // ==========================================================
//   // PAGE 2 — WIKIPEDIA
//   // ==========================================================

//   else {

//     if (wikiTitle.length() == 0) {

//       display.setCursor(0, 20);

//       display.print(
//         "Wikipedia match"
//       );

//       display.setCursor(0, 32);

//       display.print(
//         "not found."
//       );

//       display.setCursor(0, 56);

//       display.print(
//         "L/R page  * back"
//       );

//     } else {

//       display.setCursor(0, 12);

//       String title =
//         wikiTitle;

//       if (title.length() > 20)
//         title =
//           title.substring(0, 20);

//       display.print(title);


//       int totalLines =
//         countWrappedLines(
//           wikiSummary
//         );

//       int maxScroll =
//         max(
//           0,
//           totalLines - WIKI_VISIBLE_LINES
//         );


//       if (wikiScroll > maxScroll)
//         wikiScroll = maxScroll;


//       for (int i = 0; i < WIKI_VISIBLE_LINES; i++) {

//         int lineIndex =
//           wikiScroll + i;

//         if (lineIndex >= totalLines)
//           break;

//         String line =
//           getWrappedLine(
//             wikiSummary,
//             lineIndex
//           );

//         display.setCursor(
//           0,
//           22 + i * 8
//         );

//         display.print(line);
//       }


//       display.setCursor(0, 56);

//       display.print(
//         "U/D scroll  L/R page"
//       );
//     }
//   }


//   // ==========================================================
//   // PAGE INDICATOR
//   // ==========================================================

//   display.setCursor(
//     104,
//     0
//   );

//   display.print("P");

//   display.print(
//     wikiPage + 1
//   );

//   display.print("/");

//   display.print(
//     WIKI_PAGE_COUNT
//   );


//   display.display();
// }

// void handleWikiResult() {

//   drawWikiResult();


//   // ----------------------------------------------------------
//   // SCROLL
//   // ----------------------------------------------------------

//   int vy =
//     joyVertical();

//   if (vy != 0) {

//     String text =
//       wikiPage == 0
//         ? wikiResult
//         : wikiSummary;

//     int totalLines =
//       countWrappedLines(text);

//     int maxScroll =
//       max(
//         0,
//         totalLines - WIKI_VISIBLE_LINES
//       );

//     wikiScroll =
//       changeScroll(
//         wikiScroll,
//         maxScroll,
//         vy
//       );
//   }


//   // ----------------------------------------------------------
//   // PAGE
//   // ----------------------------------------------------------

//   int hx =
//     joyHorizontal();

//   if (hx != 0) {

//     wikiPage =
//       changePage(
//         wikiPage,
//         WIKI_PAGE_COUNT,
//         hx
//       );

//     wikiScroll = 0;
//   }


//   // ----------------------------------------------------------
//   // KEYPAD
//   // ----------------------------------------------------------

//   char key =
//     getKey();


//   // ----------------------------------------------------------
//   // SAVE
//   // ----------------------------------------------------------

//   if (key == 'A') {

//     if (saveWikiToLibrary()) {

//       showMessage(
//         "SAVED",
//         "Added to library"
//       );

//     } else {

//       showMessage(
//         "SAVE FAILED",
//         "Check SD card"
//       );
//     }

//     return;
//   }


//   // ----------------------------------------------------------
//   // BACK
//   // ----------------------------------------------------------

//   if (key == '*') {

//     // IMPORTANT:
//     // Don't go home.
//     // Return to WikiReader's own menu.

//     wikiPage = 0;
//     wikiScroll = 0;

//     wikiScreen = WIKI_MENU;

//     return;
//   }
// }

// // ============================================================
// // WIKI TEXT WRAPPING
// // ============================================================

// int countWrappedLines(String text) {

//   if (text.length() == 0)
//     return 0;


//   int lines = 1;
//   int chars = 0;


//   for (int i = 0; i < text.length(); i++) {

//     char c = text[i];


//     if (c == '\n') {

//       lines++;
//       chars = 0;

//       continue;
//     }


//     chars++;

//     if (chars >= WIKI_CHARS_PER_LINE) {

//       lines++;
//       chars = 0;
//     }
//   }


//   return lines;
// }


// String getWrappedLine(
//   String text,
//   int targetLine
// ) {

//   int currentLine = 0;
//   String line = "";


//   for (int i = 0; i < text.length(); i++) {

//     char c = text[i];


//     if (c == '\n') {

//       if (currentLine == targetLine)
//         return line;

//       currentLine++;
//       line = "";

//       continue;
//     }


//     line += c;


//     if (line.length() >= WIKI_CHARS_PER_LINE) {

//       if (currentLine == targetLine)
//         return line;

//       currentLine++;

//       line = "";
//     }
//   }


//   if (currentLine == targetLine)
//     return line;


//   return "";
// }

// // ============================================================
// // WIKI LIBRARY
// // ============================================================

// void scanWikiLibrary() {

//   wikiLibraryCount = 0;

//   if (!SD.exists("/wiki"))
//     SD.mkdir("/wiki");


//   File root =
//     SD.open("/wiki");


//   if (!root || !root.isDirectory()) {

//     if (root)
//       root.close();

//     return;
//   }


//   File entry =
//     root.openNextFile();


//   while (
//     entry &&
//     wikiLibraryCount < WIKI_LIBRARY_MAX
//   ) {

//     if (!entry.isDirectory()) {

//       String name =
//         entry.name();

//       int slash =
//         name.lastIndexOf('/');

//       if (slash >= 0)
//         name =
//           name.substring(
//             slash + 1
//           );


//       wikiLibraryNames[
//         wikiLibraryCount
//       ] = name;


//       String path = "/wiki/";

//       path += name;


//       wikiLibraryPaths[
//         wikiLibraryCount
//       ] = path;


//       wikiLibraryCount++;
//     }


//     entry.close();

//     entry =
//       root.openNextFile();
//   }


//   root.close();
// }

// void drawWikiLibrary() {

//   display.clearDisplay();

//   drawHeader("LIBRARY");


//   if (wikiLibraryCount == 0) {

//     display.setCursor(0, 22);

//     display.print(
//       "Library empty"
//     );

//     display.setCursor(0, 56);

//     display.print(
//       "* back"
//     );

//     display.display();

//     return;
//   }


//   int start =
//     (wikiLibraryIndex / 4) * 4;


//   for (int i = 0; i < 4; i++) {

//     int index =
//       start + i;

//     if (index >= wikiLibraryCount)
//       break;


//     int y =
//       17 + i * 10;


//     if (index == wikiLibraryIndex) {

//       display.fillRect(
//         0,
//         y - 1,
//         128,
//         9,
//         SSD1306_WHITE
//       );

//       display.setTextColor(
//         SSD1306_BLACK
//       );
//     }


//     String name =
//       wikiLibraryNames[index];


//     // Remove .txt
//     if (name.endsWith(".txt"))
//       name.remove(
//         name.length() - 4
//       );


//     if (name.length() > 18)
//       name =
//         name.substring(0, 18);


//     display.setCursor(
//       2,
//       y
//     );


//     display.print(
//       index == wikiLibraryIndex
//         ? "> "
//         : "  "
//     );

//     display.print(
//       name
//     );


//     display.setTextColor(
//       SSD1306_WHITE
//     );
//   }


//   display.setCursor(
//     0,
//     56
//   );

//   display.print(
//     "U/D select  D open"
//   );


//   display.display();
// }


// void handleWikiLibrary() {

//   drawWikiLibrary();


//   int vy =
//     joyVertical();


//   if (
//     vy < 0 &&
//     wikiLibraryCount > 0
//   ) {

//     wikiLibraryIndex--;

//     if (wikiLibraryIndex < 0)
//       wikiLibraryIndex =
//         wikiLibraryCount - 1;
//   }


//   if (
//     vy > 0 &&
//     wikiLibraryCount > 0
//   ) {

//     wikiLibraryIndex++;

//     if (
//       wikiLibraryIndex >=
//       wikiLibraryCount
//     ) {

//       wikiLibraryIndex = 0;
//     }
//   }


//   char key =
//     getKey();


//   if (key == 'D') {

//     if (wikiLibraryCount > 0) {

//       wikiOpenedLibraryPath =
//         wikiLibraryPaths[
//           wikiLibraryIndex
//         ];


//       if (
//         loadWikiFromLibrary(
//           wikiOpenedLibraryPath
//         )
//       ) {

//         wikiPage = 0;
//         wikiScroll = 0;

//         wikiScreen =
//           WIKI_LIBRARY_VIEW;

//       } else {

//         showMessage(
//           "READ ERROR",
//           "Cannot open file"
//         );
//       }
//     }

//     return;
//   }


//   if (key == '*') {

//     wikiScreen =
//       WIKI_MENU;

//     return;
//   }
// }

// // ============================================================
// // LIBRARY VIEWER
// // ============================================================

// void drawWikiLibraryView() {

//   display.clearDisplay();

//   drawHeader("SAVED RESEARCH");


//   String text;

//   if (wikiPage == 0) {

//     text =
//       wikiResult;

//   } else {

//     text =
//       wikiSummary;
//   }


//   int totalLines =
//     countWrappedLines(text);


//   int maxScroll =
//     max(
//       0,
//       totalLines - WIKI_VISIBLE_LINES
//     );


//   if (wikiScroll > maxScroll)
//     wikiScroll = maxScroll;


//   for (int i = 0; i < WIKI_VISIBLE_LINES; i++) {

//     int lineIndex =
//       wikiScroll + i;

//     if (lineIndex >= totalLines)
//       break;


//     String line =
//       getWrappedLine(
//         text,
//         lineIndex
//       );


//     display.setCursor(
//       0,
//       14 + i * 8
//     );

//     display.print(line);
//   }


//   display.setCursor(
//     0,
//     56
//   );

//   display.print(
//     "U/D scroll L/R page"
//   );


//   display.setCursor(
//     104,
//     0
//   );

//   display.print("P");

//   display.print(
//     wikiPage + 1
//   );

//   display.print("/2");


//   display.display();
// }


// void handleWikiLibraryView() {

//   drawWikiLibraryView();


//   int vy =
//     joyVertical();


//   if (vy != 0) {

//     String text =
//       wikiPage == 0
//         ? wikiResult
//         : wikiSummary;


//     int totalLines =
//       countWrappedLines(text);


//     int maxScroll =
//       max(
//         0,
//         totalLines - WIKI_VISIBLE_LINES
//       );


//     wikiScroll =
//       changeScroll(
//         wikiScroll,
//         maxScroll,
//         vy
//       );
//   }


//   int hx =
//     joyHorizontal();


//   if (hx != 0) {

//     wikiPage =
//       changePage(
//         wikiPage,
//         WIKI_PAGE_COUNT,
//         hx
//       );

//     wikiScroll = 0;
//   }


//   char key =
//     getKey();


//   if (key == '*') {

//     wikiPage = 0;
//     wikiScroll = 0;

//     wikiScreen =
//       WIKI_LIBRARY;

//     return;
//   }
// }

// // ============================================================
// // SAVE WIKI RESULT
// // ============================================================

// String sanitizeFilename(String text) {

//   String result = "";

//   for (int i = 0; i < text.length(); i++) {

//     char c = text[i];


//     if (
//       (c >= 'a' && c <= 'z') ||
//       (c >= 'A' && c <= 'Z') ||
//       (c >= '0' && c <= '9') ||
//       c == '-' ||
//       c == '_'
//     ) {

//       result += c;

//     } else if (c == ' ') {

//       result += '_';
//     }
//   }


//   if (result.length() == 0)
//     result = "research";


//   if (result.length() > 30)
//     result =
//       result.substring(0, 30);


//   return result;
// }


// bool saveWikiToLibrary() {

//   if (!SD.begin(SD_CS, sdSPI))
//     return false;


//   if (!SD.exists("/wiki"))
//     SD.mkdir("/wiki");


//   String base =
//     sanitizeFilename(
//       wikiQuery
//     );


//   String path =
//     "/wiki/" +
//     base +
//     ".txt";


//   // Avoid overwriting an existing entry.
//   int number = 2;

//   while (SD.exists(path)) {

//     path =
//       "/wiki/" +
//       base +
//       "_" +
//       String(number) +
//       ".txt";

//     number++;

//     if (number > 99)
//       return false;
//   }


//   File f =
//     SD.open(
//       path,
//       FILE_WRITE
//     );


//   if (!f)
//     return false;


//   f.println(
//     "QUERY"
//   );

//   f.println(
//     wikiQuery
//   );

//   f.println();


//   f.println(
//     "TAVILY"
//   );

//   f.println(
//     wikiResult
//   );

//   f.println();


//   f.println(
//     "WIKIPEDIA"
//   );

//   f.println(
//     wikiTitle
//   );

//   f.println();


//   f.println(
//     wikiSummary
//   );

//   f.println();


//   f.println(
//     "WIKIPEDIA_URL"
//   );

//   f.println(
//     wikiURL
//   );


//   f.close();


//   return true;
// }

// // ============================================================
// // LOAD WIKI LIBRARY FILE
// // ============================================================

// bool loadWikiFromLibrary(String path) {

//   File f =
//     SD.open(path);


//   if (!f)
//     return false;


//   wikiQuery = "";
//   wikiResult = "";
//   wikiTitle = "";
//   wikiSummary = "";
//   wikiURL = "";


//   String section = "";


//   while (f.available()) {

//     String line =
//       f.readStringUntil('\n');

//     line.trim();


//     if (line == "QUERY") {

//       section = "QUERY";
//       continue;
//     }


//     if (line == "TAVILY") {

//       section = "TAVILY";
//       continue;
//     }


//     if (line == "WIKIPEDIA") {

//       section = "WIKIPEDIA";
//       continue;
//     }


//     if (line == "WIKIPEDIA_URL") {

//       section = "URL";
//       continue;
//     }


//     if (line.length() == 0)
//       continue;


//     if (section == "QUERY") {

//       if (wikiQuery.length() == 0)
//         wikiQuery = line;

//     } else if (section == "TAVILY") {

//       if (wikiResult.length() > 0)
//         wikiResult += "\n";

//       wikiResult += line;

//     } else if (section == "WIKIPEDIA") {

//       if (wikiTitle.length() == 0) {

//         wikiTitle = line;

//       } else {

//         if (wikiSummary.length() > 0)
//           wikiSummary += "\n";

//         wikiSummary += line;
//       }

//     } else if (section == "URL") {

//       wikiURL = line;
//     }
//   }


//   f.close();


//   return (
//     wikiQuery.length() > 0
//   );
// }

// // ============================================================
// // RESET WIKIREADER
// // ============================================================

// void resetWikiReader() {

//   wikiScreen = WIKI_MENU;

//   wikiQuery = "";
//   wikiResult = "";

//   wikiTitle = "";
//   wikiSummary = "";
//   wikiURL = "";

//   wikiCapsOn = false;

//   wikiPage = 0;
//   wikiScroll = 0;

//   wikiOpenedLibraryPath = "";

//   wikiLibraryIndex = 0;
// }

// // ============================================================
// // CENTRAL WIKIREADER
// // ============================================================

// void handleWikiReader() {

//   switch (wikiScreen) {

//     case WIKI_MENU:
//       handleWikiMenu();
//       break;

//     case WIKI_SEARCH:
//       handleWikiSearch();
//       break;

//     case WIKI_RESULT:
//       handleWikiResult();
//       break;

//     case WIKI_LIBRARY:
//       handleWikiLibrary();
//       break;

//     case WIKI_LIBRARY_VIEW:
//       handleWikiLibraryView();
//       break;
//   }
// }
