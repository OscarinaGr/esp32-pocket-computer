#include "game_scores.h"

#include "../../hardware/sd_card.h"

namespace {

    const char* SCORE_FILE = "/config/game_scores.txt";

    int snakeHighScore = 0;
    int pongHighScore = 0;
    int flappyHighScore = 0;

    int* getScorePointer(GameId game) {

        switch (game) {

            case GAME_SNAKE:
                return &snakeHighScore;

            case GAME_PONG:
                return &pongHighScore;

            case GAME_FLAPPY:
                return &flappyHighScore;

            default:
                return nullptr;
        }
    }

}

void loadGameScores() {

    snakeHighScore = 0;
    pongHighScore = 0;
    flappyHighScore = 0;

    String data;

    if (!sdReadText(SCORE_FILE, data)) {
        return;
    }

    int start = 0;

    while (start < data.length()) {

        int end = data.indexOf('\n', start);

        if (end == -1) {
            end = data.length();
        }

        String line = data.substring(start, end);
        line.trim();

        int separator = line.indexOf('=');

        if (separator > 0) {

            String name = line.substring(0, separator);
            String value = line.substring(separator + 1);

            name.trim();
            value.trim();

            int score = value.toInt();

            if (name == "snake") {
                snakeHighScore = score;
            }
            else if (name == "pong") {
                pongHighScore = score;
            }
            else if (name == "flappy") {
                flappyHighScore = score;
            }
        }

        start = end + 1;
    }
}

void saveGameScores() {

    String data;

    data += "snake=";
    data += snakeHighScore;
    data += "\n";

    data += "pong=";
    data += pongHighScore;
    data += "\n";

    data += "flappy=";
    data += flappyHighScore;
    data += "\n";

    sdWriteText(SCORE_FILE, data);
}