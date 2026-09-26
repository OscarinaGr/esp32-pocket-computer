
#pragma once

#include <Arduino.h>

// Sends a WhatsApp message through the Cloudflare Worker.
//
// chatId example:
//   "628123456789@c.us"
//
// Returns true if the Worker accepts the request.
bool sendWhatsApp(const char* chatId, const char* message);
