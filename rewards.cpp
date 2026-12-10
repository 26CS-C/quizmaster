// rewards.cpp
// MEMBER 3 (Moiz): Levels and Rewards
// Level names, level unlock, XP points and badges.

#include "quizmaster.h"

const int PASS_SCORE = 20;      // minimum score to unlock the next level (about 2 correct answers)

// ---------- 1. Level number to name ----------
string levelName(int level) {
    if (level == 1) return "Easy";
    if (level == 2) return "Medium";
    if (level == 3) return "Hard";
    return "Unknown";
}

// ---------- 2. Badge from XP ----------
// Beginner: 0 to 49 | Bronze: 50 to 149 | Silver: 150 to 299 | Gold: 300 or more
string getBadge(int xp) {
    if (xp >= 300) return "Gold";
    if (xp >= 150) return "Silver";
    if (xp >= 50)  return "Bronze";
    return "Beginner";
}

// ---------- 3. Add XP (1 mark = 1 XP) and announce a new badge ----------
void addXP(Player &p, int points) {
    string oldBadge = getBadge(p.xp);     // badge before adding
    p.xp += points;
    string newBadge = getBadge(p.xp);     // badge after adding

    cout << "+" << points << " XP (total " << p.xp << " XP)\n";
    if (oldBadge != newBadge) {
        cout << "*** New badge earned: " << newBadge << "! ***\n";
    }
}

// ---------- 4. Unlock the next level if the score is good enough ----------
void unlockNextLevel(Player &p, int level, int score) {
    if (score < PASS_SCORE) {
        cout << "Score " << score << ". You need at least " << PASS_SCORE
             << " to unlock the next level. Try again!\n";
        return;
    }

    // only unlock when the player passed their highest unlocked level
    if (level == p.unlockedLevel && level < 3) {
        p.unlockedLevel++;
        cout << "Level unlocked: " << levelName(p.unlockedLevel) << "!\n";
    } else if (level == 3) {
        cout << "Congratulations! You completed all levels!\n";
    }
}

// ---------- 5. Show rewards (used in the player profile) ----------
void showRewards(const Player &p) {
    cout << "XP: " << p.xp << "\n";
    cout << "Badge: " << getBadge(p.xp) << "\n";
    cout << "Unlocked levels: ";
    for (int i = 1; i <= p.unlockedLevel; i++) {
        cout << levelName(i);
        if (i < p.unlockedLevel) cout << ", ";
    }
    cout << "\n";
}
