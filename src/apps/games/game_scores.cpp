#include "game_scores.h"

#include "../../hardware/sd_card.h"

namespace {

    const char* SCORE_FILE = "/config/game_scores.txt";

    int highScores[3] = {
        0, // Snake
        0, // Pong
        0  // Flappy
    };

    // --------------------------------------------------------
    // Game indices
    // --------------------------------------------------------

    const int SNAKE_INDEX  = 0;
    const int PONG_INDEX   = 1;
    const int FLAPPY_INDEX = 2;

}


// ============================================================
// LOAD SCORES
// ============================================================

void loadGameScores() {

    // Defaults
    highScores[SNAKE_INDEX] = 0;
    highScores[PONG_INDEX] = 0;
    highScores[FLAPPY_INDEX] = 0;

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
                highScores[SNAKE_INDEX] = score;
            }
            else if (name == "pong") {
                highScores[PONG_INDEX] = score;
            }
            else if (name == "flappy") {
                highScores[FLAPPY_INDEX] = score;
            }
        }

        start = end + 1;
    }
}


// ============================================================
// SAVE SCORES
// ============================================================

void saveGameScores() {

    String data;

    data += "snake=";
    data += highScores[SNAKE_INDEX];
    data += "\n";

    data += "pong=";
    data += highScores[PONG_INDEX];
    data += "\n";

    data += "flappy=";
    data += highScores[FLAPPY_INDEX];
    data += "\n";

    sdWriteText(SCORE_FILE, data);
}


// ============================================================
// GET HIGH SCORE
// ============================================================

int getHighScore(int gameIndex) {

    if (gameIndex < 0 || gameIndex >= 3) {
        return 0;
    }

    return highScores[gameIndex];
}


// ============================================================
// UPDATE HIGH SCORE
// ============================================================

bool updateHighScore(int gameIndex, int score) {

    if (gameIndex < 0 || gameIndex >= 3) {
        return false;
    }

    if (score <= highScores[gameIndex]) {
        return false;
    }

    highScores[gameIndex] = score;

    saveGameScores();

    return true;
}