#pragma once
#include <string>
#include <vector>

namespace bingo::records {

struct HistoryEntry {
    std::string player1, player2;
    std::string winner;   // empty when the match was abandoned
    int         turns = 0;
    int         boardSize = 0;
};

struct ScoreEntry {
    std::string name;
    int         wins = 0;
};

constexpr size_t kMaxHistory = 50;
constexpr size_t kMaxScores  = 10;

// Newest first.
std::vector<HistoryEntry> loadHistory();
void                      addHistory(const HistoryEntry& entry);

// Best first.
std::vector<ScoreEntry> loadScores();
void                    addWin(const std::string& playerName);

} // namespace bingo::records
