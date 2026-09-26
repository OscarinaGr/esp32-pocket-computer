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
constexpr int MAX_MESSAGES = 20;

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
int historyScroll = 0;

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
    historyScroll = 0;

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
    display.setTextColor(SSD1306_WHITE);

    // ========================================================
    // HEADER
    // ========================================================

    String chatName = chats[selectedChat].name;

    if (chatName.length() == 0)
        chatName = "Chat";

    if (chatName.length() > 20)
        chatName = chatName.substring(0, 20);

    display.setCursor(0, 0);
    display.print(chatName);

    // ========================================================
    // EMPTY
    // ========================================================

    if (messageCount == 0) {

        display.setCursor(0, 20);
        display.print("No messages");

        display.setCursor(0, 56);
        display.print("D: message");

        display.display();
        return;
    }

    // ========================================================
    // BUILD RENDERED LINES
    // ========================================================

    struct HistoryLine {
        String text;
    };

    constexpr int MAX_LINES = 100;
    constexpr int CHARS_PER_LINE = 21;

    HistoryLine lines[MAX_LINES];
    int lineCount = 0;

    // GREEN-API history:
    // messages[0] = newest
    //
    // Render oldest -> newest.
    for (int i = messageCount - 1; i >= 0; i--) {

        if (lineCount >= MAX_LINES)
            break;

        // ----------------------------------------------------
        // SENDER
        // ----------------------------------------------------

        String sender;

        if (messages[i].type == "outgoing") {

            sender = "You";

        } else {

            sender = messages[i].senderName;

            if (sender.length() == 0)
                sender = "Unknown";
        }

        if (sender.length() > 20)
            sender = sender.substring(0, 20);

        lines[lineCount++].text =
            sender + ":";


        // ----------------------------------------------------
        // MESSAGE
        // ----------------------------------------------------

        String text = messages[i].text;

        if (text.length() == 0)
            text = "[empty]";


        // ----------------------------------------------------
        // HANDLE EXPLICIT NEWLINES
        // ----------------------------------------------------

        while (
            text.length() > 0 &&
            lineCount < MAX_LINES
        ) {

            int newlinePos =
                text.indexOf('\n');

            String paragraph;


            // ------------------------------------------------
            // Extract one explicit line
            // ------------------------------------------------

            if (newlinePos >= 0) {

                paragraph =
                    text.substring(
                        0,
                        newlinePos
                    );

                text =
                    text.substring(
                        newlinePos + 1
                    );

            } else {

                paragraph = text;
                text = "";
            }


            // ------------------------------------------------
            // Remove CR from Windows-style \r\n
            // ------------------------------------------------

            if (paragraph.endsWith("\r"))
                paragraph.remove(
                    paragraph.length() - 1
                );


            // ------------------------------------------------
            // Empty line
            // ------------------------------------------------

            if (paragraph.length() == 0) {

                lines[lineCount++].text = "";

                continue;
            }


            // ------------------------------------------------
            // WORD WRAP
            // ------------------------------------------------

            while (
                paragraph.length() > 0 &&
                lineCount < MAX_LINES
            ) {

                // Fits completely.
                if (
                    paragraph.length() <=
                    CHARS_PER_LINE
                ) {

                    lines[lineCount++].text =
                        " " + paragraph;

                    break;
                }


                // ------------------------------------------------
                // Find a space to break on.
                // ------------------------------------------------

                int breakAt =
                    CHARS_PER_LINE;

                for (
                    int j = CHARS_PER_LINE - 1;
                    j > 0;
                    j--
                ) {

                    if (
                        paragraph.charAt(j) ==
                        ' '
                    ) {

                        breakAt = j;
                        break;
                    }
                }


                // ------------------------------------------------
                // Extract wrapped section
                // ------------------------------------------------

                String part =
                    paragraph.substring(
                        0,
                        breakAt
                    );


                while (part.endsWith(" "))
                    part.remove(
                        part.length() - 1
                    );


                lines[lineCount++].text =
                    " " + part;


                // ------------------------------------------------
                // Remove consumed text
                // ------------------------------------------------

                paragraph =
                    paragraph.substring(
                        breakAt
                    );


                // Remove spaces after break.
                while (
                    paragraph.startsWith(" ")
                ) {

                    paragraph.remove(0, 1);
                }
            }
        }

        // ====================================================
        // IMPORTANT:
        // The for-loop closes HERE.
        // ====================================================
    }


    // ========================================================
    // SCROLLING
    // ========================================================

    constexpr int FIRST_Y = 10;
    constexpr int LINE_HEIGHT = 9;
    constexpr int VISIBLE_LINES = 5;

    int maxScroll =
        max(
            0,
            lineCount - VISIBLE_LINES
        );


    historyScroll =
        constrain(
            historyScroll,
            0,
            maxScroll
        );


    // historyScroll == 0
    // -> newest content
    //
    // Larger historyScroll
    // -> older content

    int startLine =
        lineCount -
        VISIBLE_LINES -
        historyScroll;


    if (startLine < 0)
        startLine = 0;


    // ========================================================
    // DRAW
    // ========================================================

    for (
        int row = 0;
        row < VISIBLE_LINES;
        row++
    ) {

        int index =
            startLine + row;

        if (index >= lineCount)
            break;


        int y =
            FIRST_Y +
            row * LINE_HEIGHT;


        display.setCursor(0, y);

        display.print(
            lines[index].text
        );
    }


    // ========================================================
    // FOOTER
    // ========================================================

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
// ============================================================
// HANDLE HISTORY
// ============================================================

void handleHistory() {
    drawHistory();

    int movement = joyVertical(180);

    if (movement < 0) {
        // Up = older messages
        historyScroll++;
        return;
    }

    if (movement > 0) {
        // Down = newer messages
        if (historyScroll > 0)
            historyScroll--;

        return;
    }

    char key = getKey();

    if (!key)
        return;

    if (key == '*') {
        screen = WA_CHATS;
        return;
    }

    if (key == 'D') {
        composeText = "";
        resetT9();
        caps = false;
        screen = WA_COMPOSE;
        return;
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