#pragma once

// ============================================================
// GAME SCORES
// ============================================================
//
// Persistent high scores for built-in games.
// Scores are stored in:
//     /config/game_scores.txt
//
// ============================================================

void loadGameScores();

void saveGameScores();

int getHighScore(int gameIndex);

bool updateHighScore(int gameIndex, int score);