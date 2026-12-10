// engine.cpp
// MEMBER 2 (Hussain): Game Engine
// Runs one quiz: asks questions, checks answers, timer, score, streak, lifelines.

#include "quizmaster.h"

const int TIME_LIMIT = 15;      // seconds allowed per question
const int EXTRA_SECONDS = 10;   // added by the Extra Time lifeline

// ---------- 1. Score for one question ----------
// correct      : was the answer right?
// secondsTaken : how long the player took
// streak       : correct answers in a row INCLUDING this one
int calculateScore(bool correct, double secondsTaken, int streak) {
    if (!correct) return 0;

    int score = 10;                          // base marks for a correct answer

    // speed bonus: faster answer = more bonus
    if (secondsTaken <= 5)       score += 5;
    else if (secondsTaken <= 10) score += 3;
    else if (secondsTaken <= 15) score += 1;

    // streak bonus: reward lagatar sahi jawab
    if (streak >= 3)       score += 5;
    else if (streak == 2)  score += 2;

    return score;
}

// ---------- 2. 50/50 lifeline ----------
// Keeps the correct option and ONE random wrong option.
// Returns the index of the wrong option that stays.
int useFiftyFifty(const Question &q) {
    int wrong[3];
    int n = 0;
    for (int i = 0; i < 4; i++) {
        if (i != q.correct) {
            wrong[n] = i;
            n++;
        }
    }
    return wrong[rand() % 3];
}

// ---------- 3. Play one full quiz ----------
int playQuiz(Question q[], int qCount, Player &p, string category, int level) {
    int picked[QUESTIONS_PER_GAME];
    int total = pickRandomQuestions(q, qCount, category, level, picked, QUESTIONS_PER_GAME);

    if (total == 0) {
        cout << "No questions available for this category and level.\n";
        return 0;
    }

    int score = 0;
    int streak = 0;
    int correctCount = 0;
    int answeredCount = 0;

    // each lifeline can be used only once per game
    bool used5050 = false;
    bool usedSkip = false;
    bool usedTime = false;

    cout << "\n===== " << category << " | Level " << level << " =====\n";

    for (int i = 0; i < total; i++) {
        Question &cur = q[picked[i]];

        bool visible[4] = {true, true, true, true};   // which options are shown
        int limit = TIME_LIMIT;
        bool answered = false;
        bool skipped = false;
        int choice = 0;

        time_t start = time(0);                       // timer starts when the question appears

        while (!answered && !skipped) {
            cout << "\nQuestion " << i + 1 << " of " << total
                 << "   (time limit: " << limit << " sec)\n";
            cout << cur.text << "\n";
            for (int k = 0; k < 4; k++) {
                if (visible[k]) cout << "  " << k + 1 << ". " << cur.options[k] << "\n";
            }

            cout << "Lifelines:";
            if (!used5050) cout << "  [5] 50/50";
            if (!usedSkip) cout << "  [6] Skip";
            if (!usedTime) cout << "  [7] +" << EXTRA_SECONDS << " sec";
            cout << "\n";

            int input = getValidInt("Your choice: ", 1, 7);

            if (input >= 1 && input <= 4) {
                if (!visible[input - 1]) {
                    cout << "That option was removed by 50/50. Choose another.\n";
                } else {
                    choice = input - 1;
                    answered = true;
                }
            } else if (input == 5) {
                if (used5050) {
                    cout << "50/50 already used.\n";
                } else {
                    used5050 = true;
                    int keep = useFiftyFifty(cur);
                    for (int k = 0; k < 4; k++) {
                        visible[k] = (k == cur.correct || k == keep);
                    }
                }
            } else if (input == 6) {
                if (usedSkip) {
                    cout << "Skip already used.\n";
                } else {
                    usedSkip = true;
                    skipped = true;
                }
            } else {   // input == 7
                if (usedTime) {
                    cout << "Extra time already used.\n";
                } else {
                    usedTime = true;
                    limit += EXTRA_SECONDS;
                    cout << "+" << EXTRA_SECONDS << " seconds added.\n";
                }
            }
        }

        if (skipped) {
            cout << "Question skipped (no marks, streak stays).\n";
            continue;
        }

        double seconds = difftime(time(0), start);
        bool inTime = (seconds <= limit);
        bool correct = inTime && (choice == cur.correct);

        answeredCount++;
        p.totalAnswered++;

        if (correct) {
            streak++;
            correctCount++;
            p.totalCorrect++;
            int points = calculateScore(true, seconds, streak);
            score += points;
            cout << "Correct! +" << points << " marks (" << seconds
                 << " sec, streak " << streak << ")\n";
        } else {
            streak = 0;
            if (!inTime) cout << "Time's up! ";
            else         cout << "Wrong. ";
            cout << "Correct answer: " << cur.correct + 1 << ". "
                 << cur.options[cur.correct] << "\n";
        }
    }

    cout << "\n===== Game Over =====\n";
    cout << "Score: " << score << "\n";
    cout << "Correct: " << correctCount << " out of " << answeredCount << " answered\n";

    p.totalGames++;
    if (score > p.bestScore) p.bestScore = score;

    return score;
}
