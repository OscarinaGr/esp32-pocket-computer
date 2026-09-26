// ============================================================
// WHATSAPP CHAT APP
// ============================================================

#include "chat_whatsapp.h"

#include "../core/app_state.h"
#include "../services/whatsapp.h"
#include "../hardware/display.h"
#include "../hardware/joystick.h"
#include "../hardware/keypad.h"

#include "../input/t9.h"

#include <Arduino.h>


// ============================================================
// CONFIG
// ============================================================

namespace {

constexpr int MAX_CHATS = 8;
constexpr int MAX_MESSAGES = 10;

constexpr unsigned long MULTITAP_TIMEOUT = 900;


// ============================================================
// APP STATE
// ============================================================

enum WhatsAppScreen {
    WA_CHATS,
    WA_HISTORY,
    WA_COMPOSE
};

WhatsAppScreen screen = WA_CHATS;


// ============================================================
// DATA
// ============================================================

WhatsAppChat chats[MAX_CHATS];
int chatCount = 0;

WhatsAppMessage messages[MAX_MESSAGES];
int messageCount = 0;

int selectedChat = 0;

String composeText;
bool caps = false;

}

// ============================================================
// LOAD CHATS
// ============================================================

bool loadChats() {

    chatCount = 0;
    selectedChat = 0;

    return getWhatsAppChats(
        chats,
        MAX_CHATS,
        chatCount
    );
}


// ============================================================
// LOAD HISTORY
// ============================================================

bool loadHistory() {

    messageCount = 0;

    if (chatCount <= 0)
        return false;

    return getWhatsAppHistory(
        chats[selectedChat].chatId.c_str(),
        messages,
        MAX_MESSAGES,
        messageCount
    );
}


// ============================================================
// DRAW CHATS
// ============================================================

void drawChats() {

    display.clearDisplay();

    display.setTextSize(1);

    display.setCursor(0, 0);
    display.print("WhatsApp");

    display.setCursor(0, 9);
    display.print("Recent chats");

    if (chatCount == 0) {

        display.setCursor(0, 30);
        display.print("No chats");

        display.display();
        return;
    }


    int visibleStart =
        (selectedChat / 6) * 6;


    for (int i = 0; i < 6; i++) {

        int index =
            visibleStart + i;

        if (index >= chatCount)
            break;


        int y =
            20 + i * 7;


        if (index == selectedChat) {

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


        display.setCursor(2, y);

        display.print(
            index == selectedChat
                ? "> "
                : "  "
        );


        String name =
            chats[index].name;


        if (name.length() == 0)
            name = chats[index].chatId;


        // Keep enough room for unread count.

        if (name.length() > 15)
            name = name.substring(0, 15);


        display.print(name);


        if (
            chats[index].unreadCount > 0
        ) {

            display.setCursor(115, y);

            display.print(
                chats[index].unreadCount
            );
        }


        display.setTextColor(
            SSD1306_WHITE
        );
    }


    display.display();
}


// ============================================================
// DRAW HISTORY
// ============================================================

void drawHistory() {

    display.clearDisplay();

    display.setTextSize(1);


    String name =
        chats[selectedChat].name;


    if (name.length() == 0)
        name = "Chat";


    if (name.length() > 20)
        name = name.substring(0, 20);


    display.setCursor(0, 0);
    display.print(name);


    if (messageCount == 0) {

        display.setCursor(0, 20);
        display.print("No messages");

        display.setCursor(0, 55);
        display.print("D: compose");

        display.display();
        return;
    }


    // GREEN-API gives newest first.
    //
    // OLED displays the newest messages first for now.
    // We will improve scrolling later.

    int visible =
        min(messageCount, 5);


    for (int i = 0; i < visible; i++) {

        int y =
            10 + i * 9;


        display.setCursor(0, y);


        if (
            messages[i].type ==
            "outgoing"
        ) {

            display.print("You: ");

        } else {

            display.print("> ");
        }


        String text =
            messages[i].text;


        if (text.length() > 18)
            text = text.substring(0, 18);


        display.print(text);
    }


    display.setCursor(0, 57);
    display.print("D: message");


    display.display();
}


// ============================================================
// DRAW COMPOSER
// ============================================================
void drawCompose() {

    drawT9Input(
        "Message",
        composeText,
        caps
    );
}


// ============================================================
// HANDLE COMPOSER
// ============================================================
void handleCompose() {

    drawCompose();


    T9Action action =
        handleT9Input(
            composeText,
            caps
        );


    // --------------------------------------------------------
    // NOTHING HAPPENED
    // --------------------------------------------------------

    if (action == T9_NONE)
        return;


    // --------------------------------------------------------
    // TEXT CHANGED
    // --------------------------------------------------------

    if (action == T9_CHANGED)
        return;


    // --------------------------------------------------------
    // CANCEL
    // --------------------------------------------------------

    if (action == T9_CANCEL) {

        resetT9();

        composeText = "";

        screen =
            WA_HISTORY;

        return;
    }


    // --------------------------------------------------------
    // SEND
    // --------------------------------------------------------

    if (action == T9_CONFIRM) {

        if (composeText.length() == 0)
            return;


        display.clearDisplay();

        display.setCursor(0, 25);
        display.print("Sending...");

        display.display();


        bool success =
            sendWhatsApp(
                chats[selectedChat].chatId.c_str(),
                composeText.c_str()
            );


        if (success) {

            composeText = "";

            resetT9();

            loadHistory();

            screen =
                WA_HISTORY;

        } else {

            showMessage(
                "Send failed",
                "",
                1500
            );
        }


        return;
    }
}

// ============================================================
// HANDLE CHATS
// ============================================================

void handleChats() {

    drawChats();


    int movement =
        joyVertical(180);


    if (movement < 0) {

        selectedChat--;

        if (selectedChat < 0)
            selectedChat = chatCount - 1;

        return;
    }


    if (movement > 0) {

        selectedChat++;

        if (
            selectedChat >= chatCount
        ) {
            selectedChat = 0;
        }

        return;
    }


    char key =
        getKey();


    if (!key)
        return;


    // --------------------------------------------------------
    // BACK
    // --------------------------------------------------------

    if (key == '*') {

        currentApp =
            APP_HOME;

        return;
    }


    // --------------------------------------------------------
    // OPEN CHAT
    // --------------------------------------------------------

    if (key == 'D') {

        if (chatCount == 0)
            return;


        display.clearDisplay();

        display.setCursor(0, 25);
        display.print("Loading history...");

        display.display();


        if (!loadHistory()) {

            showMessage(
                "History failed",
                "",
                1500
            );

            return;
        }


        screen =
            WA_HISTORY;
    }
}


// ============================================================
// HANDLE HISTORY
// ============================================================

void handleHistory() {

    drawHistory();


    char key =
        getKey();


    if (!key)
        return;


    // --------------------------------------------------------
    // BACK
    // --------------------------------------------------------

    if (key == '*') {

        screen =
            WA_CHATS;

        return;
    }


    // --------------------------------------------------------
    // COMPOSE
    // --------------------------------------------------------
    if (key == 'D') {

        composeText = "";

        resetT9();

        caps = false;

        screen =
            WA_COMPOSE;
    }
}


// ============================================================
// PUBLIC APP HANDLER
// ============================================================

void handleChatWhatsApp() {

    static bool initialized = false;


    // --------------------------------------------------------
    // First entry
    // --------------------------------------------------------

    if (!initialized) {

        initialized = true;

        screen =
            WA_CHATS;

        selectedChat = 0;

        composeText = "";


        display.clearDisplay();

        display.setCursor(0, 25);
        display.print("Loading chats...");

        display.display();


        if (!loadChats()) {

            showMessage(
                "WhatsApp failed",
                "",
                1500
            );
        }
    }


    // --------------------------------------------------------
    // Screen handler
    // --------------------------------------------------------

    switch (screen) {

        case WA_CHATS:
            handleChats();
            break;

        case WA_HISTORY:
            handleHistory();
            break;

        case WA_COMPOSE:
            handleCompose();
            break;
    }
}