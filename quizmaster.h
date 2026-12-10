// quizmaster.h
// SHARED HEADER: all 5 members include this file.
// Do not change structs or function signatures without telling the group.

#ifndef QUIZMASTER_H
#define QUIZMASTER_H

#include <iostream>
#include <fstream>
#include <string>
#include <iomanip>
#include <ctime>
#include <cstdlib>
using namespace std;

// ---------- Constants ----------
const int MAX_QUESTIONS = 300;
const int MAX_PLAYERS = 100;
const int MAX_HISTORY = 500;
const int QUESTIONS_PER_GAME = 4;   // max questions in one game (we have 4 Easy, 3 Medium, 3 Hard per category)
const int NUM_CATEGORIES = 5;
const string CATEGORIES[NUM_CATEGORIES] = {
    "Computer Science", "General Knowledge", "Islamiat", "Sports", "Maths"};
// Levels: 1 = Easy, 2 = Medium, 3 = Hard

// ---------- Structures ----------
struct Question {
    int id;
    string category;
    int level;            // 1, 2 or 3
    string text;
    string options[4];
    int correct;          // 0 to 3 (index of correct option)
};

struct Player {
    string username;
    string password;
    int totalGames;
    int bestScore;
    int totalCorrect;
    int totalAnswered;
    int xp;
    int unlockedLevel;    // highest level unlocked (1 to 3)
};

struct GameResult {
    string username;
    string category;
    int level;
    int score;
};

// ---------- COMMON HELPER (in utils.cpp) ----------
int splitLine(const string &line, string parts[], int maxParts);  // splits a line on '|', returns how many parts

// ---------- MEMBER 1 (Maria): Question System ----------
void loadQuestions(Question q[], int &count);          // read questions.txt
void saveQuestions(Question q[], int count);           // write questions.txt
void addQuestion(Question q[], int &count);            // admin
void editQuestion(Question q[], int count);            // admin
void deleteQuestion(Question q[], int &count);         // admin
void listQuestions(Question q[], int count);           // admin: show id, category, level, text
int  pickRandomQuestions(Question q[], int count, string category, int level,
                         int picked[], int n);         // fills picked[] with indexes, returns how many found

// ---------- MEMBER 2 (Hussain): Game Engine ----------
int  playQuiz(Question q[], int qCount, Player &p, string category, int level);  // returns final score; also updates p.totalGames, bestScore, totalCorrect, totalAnswered
int  calculateScore(bool correct, double secondsTaken, int streak);              // base + speed bonus + streak bonus
int  useFiftyFifty(const Question &q);                                           // returns the wrong option that stays (the other 2 are hidden)
// (lifelines: 50/50, skip, extra time. Each can be used once per game)

// ---------- MEMBER 3 (Moiz): Levels and Rewards ----------
void unlockNextLevel(Player &p, int level, int score);   // unlock next level if score is high enough
void addXP(Player &p, int points);
string getBadge(int xp);                                 // "Bronze", "Silver", "Gold"
string levelName(int level);                             // "Easy", "Medium", "Hard"
void showRewards(const Player &p);                       // shows XP, badge and unlocked levels

// ---------- MEMBER 4 (Hunain): Players and Leaderboard ----------
bool registerPlayer(Player pl[], int &count);            // false if username already exists
int  loginPlayer(Player pl[], int count);                // returns player index, or -1 if failed
void showProfile(const Player &p);                       // games, best score, accuracy %, badge
void showLeaderboard(Player pl[], int count);            // sort by bestScore, show top 10
void showCategoryLeaderboard(GameResult h[], int hCount, string category);
void saveGameResult(GameResult h[], int &hCount, GameResult r);

// ---------- MEMBER 5 (Jaferussadiq): Menu, Validation, Files, Testing ----------
void mainMenu();                                         // main() calls only this
void adminMenu(Question q[], int &count);                // password protected
int  getValidInt(string prompt, int minVal, int maxVal); // keeps asking until valid
void loadPlayers(Player pl[], int &count);
void savePlayers(Player pl[], int count);
void loadHistory(GameResult h[], int &count);
void saveHistory(GameResult h[], int count);
void backupFiles();                                      // copy data files to *.bak

#endif
