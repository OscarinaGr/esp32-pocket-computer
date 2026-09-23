#include "wiki_library.h"

#include "wiki_reader.h"
#include "../../hardware/sd_card.h"

#include <Arduino.h>



// ============================================================
// WIKI LIBRARY
// ============================================================
void scanWikiLibrary() {

    wikiLibraryCount = 0;

    String names[WIKI_LIBRARY_MAX];
    bool isDirectory[WIKI_LIBRARY_MAX];

    int count = 0;

    if (!sdListDirectory(
            "/wiki",
            names,
            isDirectory,
            WIKI_LIBRARY_MAX,
            count
        )) {

        return;
    }


    for (int i = 0; i < count; i++) {

        if (isDirectory[i])
            continue;


        wikiLibraryNames[
            wikiLibraryCount
        ] = names[i];


        String path = "/wiki/";

        path += names[i];


        wikiLibraryPaths[
            wikiLibraryCount
        ] = path;


        wikiLibraryCount++;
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

    if (!isSDReady())
        return false;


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

    while (sdFileExists(path.c_str())) {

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


    String content;

    content += "QUERY\n";
    content += wikiQuery;
    content += "\n\n";

    content += "TAVILY\n";
    content += wikiResult;
    content += "\n\n";

    content += "WIKIPEDIA\n";
    content += wikiTitle;
    content += "\n\n";

    content += wikiSummary;
    content += "\n\n";

    content += "WIKIPEDIA_URL\n";
    content += wikiURL;


    return sdWriteText(
        path.c_str(),
        content
    );
}


// ============================================================
// LOAD WIKI LIBRARY FILE
// ============================================================

bool loadWikiFromLibrary(String path) {

    if (!isSDReady())
        return false;


    String content;

    if (!sdReadText(
            path.c_str(),
            content
        )) {

        return false;
    }


    wikiQuery = "";
    wikiResult = "";
    wikiTitle = "";
    wikiSummary = "";
    wikiURL = "";


    String section = "";


    int start = 0;

    while (start < content.length()) {

        int end =
            content.indexOf(
                '\n',
                start
            );


        String line;

        if (end >= 0) {

            line =
                content.substring(
                    start,
                    end
                );

            start = end + 1;

        } else {

            line =
                content.substring(
                    start
                );

            start =
                content.length();
        }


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


    return wikiQuery.length() > 0;
}