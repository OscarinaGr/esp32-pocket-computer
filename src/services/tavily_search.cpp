
// const char* TAVILY_API_KEY = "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";

// // ============================================================
// // TAVILY SEARCH
// // ============================================================

// String tavilySearch(String query) {

//     HTTPClient http;

//     String url = "https://api.tavily.com/search";

//     http.begin(url);

//     http.addHeader("Content-Type", "application/json");
//     http.addHeader("Authorization", String("Bearer ") + TAVILY_API_KEY);

//     // Build JSON request
//     JsonDocument requestDoc;

//     requestDoc["query"] = query;
//     requestDoc["search_depth"] = "basic";
//     requestDoc["include_answer"] = true;
//     requestDoc["include_raw_content"] = false;
//     requestDoc["max_results"] = 1;

//     String requestBody;
//     serializeJson(requestDoc, requestBody);

//     int httpCode = http.POST(requestBody);

//     if (httpCode != 200) {
//         String error = http.getString();

//         Serial.print("Tavily HTTP error: ");
//         Serial.println(httpCode);
//         Serial.println(error);

//         http.end();
//         return "Search failed";
//     }

//     String payload = http.getString();

//     http.end();

//     // Parse response
//     JsonDocument doc;

//     DeserializationError error =
//         deserializeJson(doc, payload);

//     if (error) {
//         Serial.println("Tavily JSON error");
//         return "JSON error";
//     }

//     // Tavily's generated answer
//     String answer = doc["answer"] | "";

//     if (answer.length() > 0) {
//         return answer;
//     }

//     // Fallback: use the search results
//     JsonArray results = doc["results"];

//     if (results.isNull() || results.size() == 0) {
//         return "No results found";
//     }

//     String output = "";

//     for (JsonObject result : results) {

//         String title =
//             result["title"] | "";

//         String content =
//             result["content"] | "";

//         if (title.length() > 0) {
//             output += title;
//             output += "\n";
//         }

//         if (content.length() > 0) {
//             output += content;
//             output += "\n";
//         }

//         output += "\n";
//     }

//     return output;
// }
