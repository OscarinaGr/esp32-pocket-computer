#pragma once

#include <Arduino.h>

// ============================================================
// WHATSAPP CHAT
// ============================================================

struct WhatsAppChat {
    String chatId;
    String name;
    String type;
    int unreadCount;
};


// ============================================================
// WHATSAPP MESSAGE
// ============================================================

struct WhatsAppMessage {
    String type;
    String timestamp;
    String senderName;
    String text;
};


// ============================================================
// SEND
// ============================================================

bool sendWhatsApp(
    const char* chatId,
    const char* message
);


// ============================================================
// CHAT LIST
// ============================================================

bool getWhatsAppChats(
    WhatsAppChat* chats,
    int maxChats,
    int& chatCount
);


// ============================================================
// CHAT HISTORY
// ============================================================

bool getWhatsAppHistory(
    const char* chatId,
    WhatsAppMessage* messages,
    int maxMessages,
    int& messageCount
);

void testWhatsAppService();