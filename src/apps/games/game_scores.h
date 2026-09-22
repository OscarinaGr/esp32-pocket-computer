#pragma once

// ============================================================
// GAME SCORES
// ============================================================
//
// Persistent high scores for built-in games.
// Scores are stored on the SD card in:
//     /config/game_scores.txt
//
// File format:
//     snake=127
//     pong=42
//     flappy=18
//
// ============================================================

enum GameId {
    GAME_SNAKE,
    GAME_PONG,
    GAME_FLAPPY
};

// Load all saved scores from the SD card.
// Call once during game-system initialization.
void loadGameScores();

// Save all current scores to the SD card.
void saveGameScores();

// Get the current saved high score for a game.
int getHighScore(GameId game);

// Update a game's high score if the supplied score is higher.
//
// Returns true if a new high score was set.
// Returns false if the score did not beat the existing high score.
bool updateHighScore(GameId game, int score);
