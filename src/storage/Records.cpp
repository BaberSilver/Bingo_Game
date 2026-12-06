#include "Records.hpp"

#include <algorithm>
#include <fstream>
#include <sstream>

#include "Paths.hpp"

namespace fs = std::filesystem;

namespace bingo::records {
namespace {

fs::path historyFile() { return paths::dataDir() / "history.txt"; }
fs::path scoreFile() { return paths::dataDir() / "highscores.txt"; }

void saveScores(const std::vector<ScoreEntry>& scores) {
    std::ofstream out(scoreFile());
    for (const ScoreEntry& s : scores) out << s.wins << '\t' << s.name << '\n';
}

} // namespace

std::vector<HistoryEntry> loadHistory() {
    std::vector<HistoryEntry> entries;
    std::ifstream in(historyFile());
    std::string line;
    while (std::getline(in, line)) {
        std::istringstream fields(line);
        HistoryEntry e;
        std::string turns, size;
        if (std::getline(fields, e.player1, '\t') && std::getline(fields, e.player2, '\t') &&
            std::getline(fields, e.winner, '\t') && std::getline(fields, turns, '\t') &&
            std::getline(fields, size, '\t')) {
            try {
                e.turns     = std::stoi(turns);
                e.boardSize = std::stoi(size);
                entries.push_back(std::move(e));
            } catch (...) {
                // Skip damaged lines instead of losing the whole file.
            }
        }
    }
    std::reverse(entries.begin(), entries.end());
    return entries;
}

void addHistory(const HistoryEntry& entry) {
    std::vector<HistoryEntry> entries = loadHistory();   // newest first
    entries.insert(entries.begin(), entry);
    if (entries.size() > kMaxHistory) entries.resize(kMaxHistory);

    std::ofstream out(historyFile());
    for (auto it = entries.rbegin(); it != entries.rend(); ++it) {   // stored oldest first
        out << it->player1 << '\t' << it->player2 << '\t' << it->winner << '\t'
            << it->turns << '\t' << it->boardSize << '\n';
    }
}

std::vector<ScoreEntry> loadScores() {
    std::vector<ScoreEntry> scores;
    std::ifstream in(scoreFile());
    std::string line;
    while (std::getline(in, line)) {
        std::istringstream fields(line);
        ScoreEntry s;
        std::string wins;
        if (std::getline(fields, wins, '\t') && std::getline(fields, s.name)) {
            try {
                s.wins = std::stoi(wins);
                scores.push_back(std::move(s));
            } catch (...) {
            }
        }
    }
    return scores;
}

void addWin(const std::string& playerName) {
    std::vector<ScoreEntry> scores = loadScores();
    auto it = std::find_if(scores.begin(), scores.end(),
                           [&](const ScoreEntry& s) { return s.name == playerName; });
    if (it != scores.end()) ++it->wins;
    else scores.push_back({playerName, 1});

    std::stable_sort(scores.begin(), scores.end(),
                     [](const ScoreEntry& a, const ScoreEntry& b) { return a.wins > b.wins; });
    if (scores.size() > kMaxScores) scores.resize(kMaxScores);
    saveScores(scores);
}

} // namespace bingo::records
