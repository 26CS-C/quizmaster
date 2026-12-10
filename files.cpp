// files.cpp
// MEMBER 5 (Jaferussadiq): File handling
// Save/load players and game history, and make backups.

#include "quizmaster.h"

// ---------- Players: players.txt ----------
// username|password|totalGames|bestScore|totalCorrect|totalAnswered|xp|unlockedLevel
void loadPlayers(Player pl[], int &count) {
    count = 0;
    ifstream file("players.txt");
    if (!file) return;                     // first run: file does not exist yet

    string line;
    string parts[8];
    while (getline(file, line) && count < MAX_PLAYERS) {
        if (line.empty()) continue;
        if (splitLine(line, parts, 8) < 8) continue;    // skip broken lines

        pl[count].username = parts[0];
        pl[count].password = parts[1];
        pl[count].totalGames = stoi(parts[2]);
        pl[count].bestScore = stoi(parts[3]);
        pl[count].totalCorrect = stoi(parts[4]);
        pl[count].totalAnswered = stoi(parts[5]);
        pl[count].xp = stoi(parts[6]);
        pl[count].unlockedLevel = stoi(parts[7]);
        count++;
    }
    file.close();
}

void savePlayers(Player pl[], int count) {
    ofstream file("players.txt");
    for (int i = 0; i < count; i++) {
        file << pl[i].username << "|" << pl[i].password << "|"
             << pl[i].totalGames << "|" << pl[i].bestScore << "|"
             << pl[i].totalCorrect << "|" << pl[i].totalAnswered << "|"
             << pl[i].xp << "|" << pl[i].unlockedLevel << "\n";
    }
    file.close();
}

// ---------- History: history.txt ----------
// username|category|level|score
void loadHistory(GameResult h[], int &count) {
    count = 0;
    ifstream file("history.txt");
    if (!file) return;

    string line;
    string parts[4];
    while (getline(file, line) && count < MAX_HISTORY) {
        if (line.empty()) continue;
        if (splitLine(line, parts, 4) < 4) continue;

        h[count].username = parts[0];
        h[count].category = parts[1];
        h[count].level = stoi(parts[2]);
        h[count].score = stoi(parts[3]);
        count++;
    }
    file.close();
}

void saveHistory(GameResult h[], int count) {
    ofstream file("history.txt");
    for (int i = 0; i < count; i++) {
        file << h[i].username << "|" << h[i].category << "|"
             << h[i].level << "|" << h[i].score << "\n";
    }
    file.close();
}

// ---------- Backup ----------
// Copies one file line by line. Returns false if the source file does not exist.
static bool copyFile(string from, string to) {
    ifstream in(from.c_str());
    if (!in) return false;
    ofstream out(to.c_str());
    string line;
    while (getline(in, line)) {
        out << line << "\n";
    }
    return true;
}

void backupFiles() {
    string names[3] = {"questions.txt", "players.txt", "history.txt"};
    for (int i = 0; i < 3; i++) {
        if (copyFile(names[i], names[i] + ".bak")) {
            cout << names[i] << " backed up to " << names[i] << ".bak\n";
        } else {
            cout << names[i] << " not found, skipped.\n";
        }
    }
}
