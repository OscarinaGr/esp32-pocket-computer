#include "wikipedia.h"

#include <Arduino.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

#include "../input/t9.h"

String wikiTitle = "";
String wikiSummary = "";
String wikiURL = "";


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

