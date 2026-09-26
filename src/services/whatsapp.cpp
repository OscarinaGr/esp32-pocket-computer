// ============================================================
// WHATSAPP SERVICE
// ============================================================

#include "whatsapp.h"

#include "../config.h"
#include "../secrets.h"

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// ============================================================
// CONFIG
// ============================================================

static const char* WHATSAPP_WORKER_URL =
    "https://gentle-snowflake-b47f.optimation.workers.dev";


// ============================================================
// HELPERS
// ============================================================

static void addAuthHeader(HTTPClient& http) {

    String auth =
        "Bearer " +
        String(ESP32_API_KEY);

    http.addHeader(
        "Authorization",
        auth
    );
}


// ============================================================
// SEND MESSAGE
// ============================================================

bool sendWhatsApp(
    const char* chatId,
    const char* message
) {

    if (WiFi.status() != WL_CONNECTED)
        return false;

    if (!chatId || !message)
        return false;

    if (strlen(chatId) == 0)
        return false;

    if (strlen(message) == 0)
        return false;


    HTTPClient http;

    http.begin(
        WHATSAPP_WORKER_URL
    );

    addAuthHeader(http);

    http.addHeader(
        "Content-Type",
        "application/json"
    );


    // --------------------------------------------------------
    // JSON
    // --------------------------------------------------------

    JsonDocument doc;

    doc["chatId"] = chatId;
    doc["message"] = message;

    String payload;

    serializeJson(
        doc,
        payload
    );


    // --------------------------------------------------------
    // POST
    // --------------------------------------------------------

    int status =
        http.POST(payload);


    bool success =
        status >= 200 &&
        status < 300;


    http.end();

    return success;
}


// ============================================================
// GET RECENT CHATS
// ============================================================

bool getWhatsAppChats(
    WhatsAppChat* chats,
    int maxChats,
    int& chatCount
) {

    chatCount = 0;


    if (WiFi.status() != WL_CONNECTED)
        return false;

    if (!chats || maxChats <= 0)
        return false;


    HTTPClient http;


    String url =
        String(WHATSAPP_WORKER_URL) +
        "/chats?count=" +
        String(maxChats);


    http.begin(url);

    addAuthHeader(http);


    int status =
        http.GET();


    if (
        status < 200 ||
        status >= 300
    ) {

        http.end();

        return false;
    }


    String response =
        http.getString();


    http.end();


    // --------------------------------------------------------
    // Parse JSON
    // --------------------------------------------------------

    JsonDocument doc;

    DeserializationError error =
        deserializeJson(
            doc,
            response
        );


    if (error)
        return false;


    if (!doc.is<JsonArray>())
        return false;


    JsonArray array =
        doc.as<JsonArray>();


    for (
        JsonObject chat : array
    ) {

        if (chatCount >= maxChats)
            break;


        chats[chatCount].chatId =
            chat["id"] |
            "";

        chats[chatCount].name =
            chat["name"] |
            "";

        chats[chatCount].type =
            chat["type"] |
            "";

        chats[chatCount].unreadCount =
            chat["unreadCount"] |
            0;


        chatCount++;
    }


    return true;
}


// ============================================================
// GET CHAT HISTORY
// ============================================================

bool getWhatsAppHistory(
    const char* chatId,
    WhatsAppMessage* messages,
    int maxMessages,
    int& messageCount
) {

    messageCount = 0;


    if (WiFi.status() != WL_CONNECTED)
        return false;

    if (!chatId)
        return false;

    if (!messages || maxMessages <= 0)
        return false;


    HTTPClient http;


    String url =
        String(WHATSAPP_WORKER_URL) +
        "/history";


    http.begin(url);

    addAuthHeader(http);

    http.addHeader(
        "Content-Type",
        "application/json"
    );


    // --------------------------------------------------------
    // Request JSON
    // --------------------------------------------------------

    JsonDocument request;

    request["chatId"] = chatId;
    request["count"] = maxMessages;


    String payload;

    serializeJson(
        request,
        payload
    );


    // --------------------------------------------------------
    // POST
    // --------------------------------------------------------

    int status =
        http.POST(payload);


    if (
        status < 200 ||
        status >= 300
    ) {

        http.end();

        return false;
    }


    String response =
        http.getString();


    http.end();


    // --------------------------------------------------------
    // Parse response
    // --------------------------------------------------------

    JsonDocument doc;

    DeserializationError error =
        deserializeJson(
            doc,
            response
        );


    if (error)
        return false;


    if (!doc.is<JsonArray>())
        return false;


    JsonArray array =
        doc.as<JsonArray>();


    for (
        JsonObject msg : array
    ) {

        if (
            messageCount >= maxMessages
        )
            break;


        messages[messageCount].type =
            msg["type"] |
            "";


        messages[messageCount].timestamp =
            msg["timestamp"] |
            "";

        messages[messageCount].senderName =
            msg["senderName"] |
            "";


        // GREEN-API text messages
        String text =
            msg["textMessage"] |
            "";

        if (text.length() == 0) {
            text = "[unsupported]";
        }

        messages[messageCount].text = text;

        messageCount++;
    }


    return true;
}

void testWhatsAppService() {

    Serial.println();
    Serial.println("================================");
    Serial.println("WHATSAPP SERVICE TEST");
    Serial.println("================================");


    // ========================================================
    // TEST CHATS
    // ========================================================

    WhatsAppChat chats[10];
    int chatCount = 0;

    Serial.println();
    Serial.println("[1] Testing getWhatsAppChats()...");

    bool chatsOk =
        getWhatsAppChats(
            chats,
            10,
            chatCount
        );

    if (!chatsOk) {

        Serial.println("FAILED: getWhatsAppChats()");
        return;
    }

    Serial.print("SUCCESS: ");
    Serial.print(chatCount);
    Serial.println(" chats");


    for (int i = 0; i < chatCount; i++) {

        Serial.print("  [");
        Serial.print(i);
        Serial.print("] ");

        Serial.print("id=");
        Serial.print(chats[i].chatId);

        Serial.print(" | name=");
        Serial.print(chats[i].name);

        Serial.print(" | type=");
        Serial.print(chats[i].type);

        Serial.print(" | unread=");
        Serial.println(
            chats[i].unreadCount
        );
    }


    // ========================================================
    // TEST HISTORY
    // ========================================================

    if (chatCount == 0) {

        Serial.println();
        Serial.println(
            "No chats available for history test."
        );

        return;
    }


    Serial.println();
    Serial.println(
        "[2] Testing getWhatsAppHistory()..."
    );


    WhatsAppMessage messages[10];
    int messageCount = 0;


    bool historyOk =
        getWhatsAppHistory(
            chats[0].chatId.c_str(),
            messages,
            10,
            messageCount
        );


    if (!historyOk) {

        Serial.println(
            "FAILED: getWhatsAppHistory()"
        );

        return;
    }


    Serial.print("SUCCESS: ");
    Serial.print(messageCount);
    Serial.println(" messages");


    for (int i = 0; i < messageCount; i++) {

        Serial.print("  [");
        Serial.print(i);
        Serial.print("] ");

        Serial.print("type=");
        Serial.print(messages[i].type);

        Serial.print(" | timestamp=");
        Serial.print(messages[i].timestamp);

        Serial.print(" | text=");
        Serial.println(messages[i].text);
    }


    Serial.println();
    Serial.println("================================");
    Serial.println("WHATSAPP SERVICE TEST COMPLETE");
    Serial.println("================================");
}