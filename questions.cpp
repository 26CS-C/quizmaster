// questions.cpp
// MEMBER 1 (Maria): Question System
// Load/save questions, admin add/edit/delete, random selection.

#include "quizmaster.h"

// ---------- small private helpers (only used in this file) ----------

// The file uses '|' as a separator, so a '|' typed inside a question would break it.
static string cleanText(string s) {
    for (size_t i = 0; i < s.length(); i++) {
        if (s[i] == '|') s[i] = '-';
    }
    return s;
}

// Returns the array position of the question with this id, or -1 if not found.
static int findQuestionById(Question q[], int count, int id) {
    for (int i = 0; i < count; i++) {
        if (q[i].id == id) return i;
    }
    return -1;
}

// ---------- 1. Load questions from file ----------
void loadQuestions(Question q[], int &count) {
    count = 0;
    ifstream file("questions.txt");
    if (!file) {
        cout << "questions.txt not found.\n";
        return;
    }

    string line;
    string parts[9];
    while (getline(file, line) && count < MAX_QUESTIONS) {
        if (line.empty()) continue;                       // skip blank lines
        if (splitLine(line, parts, 9) < 9) continue;      // skip broken lines

        q[count].id = stoi(parts[0]);
        q[count].category = parts[1];
        q[count].level = stoi(parts[2]);
        q[count].text = parts[3];
        for (int i = 0; i < 4; i++) q[count].options[i] = parts[4 + i];
        q[count].correct = stoi(parts[8]);
        count++;
    }
    file.close();
}

// ---------- 2. Save all questions to file ----------
void saveQuestions(Question q[], int count) {
    ofstream file("questions.txt");     // this overwrites the old file
    for (int i = 0; i < count; i++) {
        file << q[i].id << "|" << q[i].category << "|" << q[i].level << "|"
             << q[i].text << "|"
             << q[i].options[0] << "|" << q[i].options[1] << "|"
             << q[i].options[2] << "|" << q[i].options[3] << "|"
             << q[i].correct << "\n";
    }
    file.close();
}

// ---------- 3. Show all questions (for admin) ----------
void listQuestions(Question q[], int count) {
    cout << "\n--- All Questions (" << count << ") ---\n";
    for (int i = 0; i < count; i++) {
        cout << "ID " << q[i].id << " | " << q[i].category
             << " | Level " << q[i].level << " | " << q[i].text << "\n";
    }
}

// ---------- 4. Add a new question (admin) ----------
void addQuestion(Question q[], int &count) {
    if (count >= MAX_QUESTIONS) {
        cout << "Question bank is full.\n";
        return;
    }

    Question n;

    // new id = biggest existing id + 1
    int maxId = 0;
    for (int i = 0; i < count; i++) {
        if (q[i].id > maxId) maxId = q[i].id;
    }
    n.id = maxId + 1;

    cout << "\nCategories:\n";
    for (int i = 0; i < NUM_CATEGORIES; i++) {
        cout << i + 1 << ". " << CATEGORIES[i] << "\n";
    }
    n.category = CATEGORIES[getValidInt("Choose category: ", 1, NUM_CATEGORIES) - 1];
    n.level = getValidInt("Level (1=Easy, 2=Medium, 3=Hard): ", 1, 3);

    cout << "Question: ";
    getline(cin, n.text);
    n.text = cleanText(n.text);

    for (int i = 0; i < 4; i++) {
        cout << "Option " << i + 1 << ": ";
        getline(cin, n.options[i]);
        n.options[i] = cleanText(n.options[i]);
    }
    n.correct = getValidInt("Correct option (1-4): ", 1, 4) - 1;   // stored as 0 to 3

    q[count] = n;
    count++;
    saveQuestions(q, count);
    cout << "Question added.\n";
}

// ---------- 5. Edit a question (admin) ----------
void editQuestion(Question q[], int count) {
    int id = getValidInt("Enter question ID to edit: ", 1, 999999);
    int pos = findQuestionById(q, count, id);
    if (pos == -1) {
        cout << "No question with that ID.\n";
        return;
    }

    cout << "Current: " << q[pos].text << "\n";
    for (int i = 0; i < 4; i++) {
        cout << "  " << i + 1 << ") " << q[pos].options[i];
        if (i == q[pos].correct) cout << "  (correct)";
        cout << "\n";
    }

    cout << "\n1. Change question text\n2. Change options\n3. Change correct answer\n4. Cancel\n";
    int choice = getValidInt("Choice: ", 1, 4);

    if (choice == 1) {
        cout << "New question: ";
        getline(cin, q[pos].text);
        q[pos].text = cleanText(q[pos].text);
    } else if (choice == 2) {
        for (int i = 0; i < 4; i++) {
            cout << "New option " << i + 1 << ": ";
            getline(cin, q[pos].options[i]);
            q[pos].options[i] = cleanText(q[pos].options[i]);
        }
    } else if (choice == 3) {
        q[pos].correct = getValidInt("Correct option (1-4): ", 1, 4) - 1;
    } else {
        return;
    }

    saveQuestions(q, count);
    cout << "Question updated.\n";
}

// ---------- 6. Delete a question (admin) ----------
void deleteQuestion(Question q[], int &count) {
    int id = getValidInt("Enter question ID to delete: ", 1, 999999);
    int pos = findQuestionById(q, count, id);
    if (pos == -1) {
        cout << "No question with that ID.\n";
        return;
    }

    // shift every later question one place to the left
    for (int i = pos; i < count - 1; i++) {
        q[i] = q[i + 1];
    }
    count--;
    saveQuestions(q, count);
    cout << "Question deleted.\n";
}

// ---------- 7. Pick n random questions of a category and level ----------
// Fills picked[] with array positions (not the questions themselves).
// Returns how many questions were actually found (can be less than n).
int pickRandomQuestions(Question q[], int count, string category, int level,
                        int picked[], int n) {
    int matches[MAX_QUESTIONS];
    int found = 0;

    // Step A: collect positions of all questions that match
    for (int i = 0; i < count; i++) {
        if (q[i].category == category && q[i].level == level) {
            matches[found] = i;
            found++;
        }
    }

    // Step B: shuffle them (Fisher-Yates shuffle)
    for (int i = found - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int temp = matches[i];
        matches[i] = matches[j];
        matches[j] = temp;
    }

    // Step C: take the first n (so no question repeats in one game)
    int take = (found < n) ? found : n;
    for (int i = 0; i < take; i++) {
        picked[i] = matches[i];
    }
    return take;
}
