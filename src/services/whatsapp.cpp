
// ============================================================
// WHATSAPP SERVICE
// ============================================================

#include "whatsapp.h"

#include "../secrets.h"

#include <WiFi.h>
#include <HTTPClient.h>

// ============================================================
// CONFIGURATION
// ============================================================

namespace {

    const char* WHATSAPP_WORKER_URL =
        "https://gentle-snowflake-b47f.optimation.workers.dev/";

}

// ============================================================
// SEND WHATSAPP
// ============================================================

bool sendWhatsApp(const char* chatId, const char* message) {

    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("[WhatsApp] WiFi not connected");
        return false;
    }

    if (!chatId || !message) {
        Serial.println("[WhatsApp] Invalid arguments");
        return false;
    }

    HTTPClient http;

    http.begin(WHATSAPP_WORKER_URL);

    // API authentication
    http.addHeader(
        "Authorization",
        String("Bearer ") + ESP32_API_KEY
    );

    http.addHeader(
        "Content-Type",
        "application/json"
    );

    // --------------------------------------------------------
    // Build JSON
    // --------------------------------------------------------

    String payload = "{";
    payload += "\"chatId\":\"";
    payload += chatId;
    payload += "\",";
    payload += "\"message\":\"";

    // Basic JSON escaping
    for (const char* p = message; *p; p++) {

        switch (*p) {

            case '\\':
                payload += "\\\\";
                break;

            case '"':
                payload += "\\\"";
                break;

            case '\n':
                payload += "\\n";
                break;

            case '\r':
                payload += "\\r";
                break;

            case '\t':
                payload += "\\t";
                break;

            default:
                payload += *p;
                break;
        }
    }

    payload += "\"}";

    // --------------------------------------------------------
    // Send request
    // --------------------------------------------------------

    Serial.println("[WhatsApp] Sending message...");

    int httpCode = http.POST(payload);

    if (httpCode > 0) {

        Serial.printf(
            "[WhatsApp] HTTP %d\n",
            httpCode
        );

        String response = http.getString();

        Serial.println(
            "[WhatsApp] Response:"
        );

        Serial.println(response);

        http.end();

        return httpCode >= 200 && httpCode < 300;
    }

    Serial.printf(
        "[WhatsApp] Request failed: %s\n",
        http.errorToString(httpCode).c_str()
    );

    http.end();

    return false;
}