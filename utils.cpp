// utils.cpp
// Common helper functions used by everyone.

#include "quizmaster.h"

// Splits one line of a file into parts using the '|' character.
// Example: "1|Maths|1|What is 7 x 8?" becomes parts[0]="1", parts[1]="Maths", ...
// Returns how many parts were found.
int splitLine(const string &line, string parts[], int maxParts) {
    int count = 0;
    string current = "";

    for (size_t i = 0; i < line.length(); i++) {
        if (line[i] == '|') {            // separator found: one part is complete
            if (count < maxParts) parts[count] = current;
            count++;
            current = "";
        } else {
            current += line[i];          // keep building the current part
        }
    }
    if (count < maxParts) parts[count] = current;   // the last part has no '|' after it
    count++;

    return (count > maxParts) ? maxParts : count;
}

// Keeps asking until the user types a whole number between minVal and maxVal.
// This stops the program from crashing when someone types letters.
int getValidInt(string prompt, int minVal, int maxVal) {
    string s;
    while (true) {
        cout << prompt;
        getline(cin, s);

        bool ok = !s.empty() && s.length() <= 9;
        for (size_t i = 0; i < s.length(); i++) {
            if (s[i] < '0' || s[i] > '9') ok = false;   // not a digit
        }

        if (ok) {
            int value = stoi(s);                         // text to number
            if (value >= minVal && value <= maxVal) return value;
        }
        cout << "Invalid input. Enter a number from " << minVal
             << " to " << maxVal << ".\n";
    }
}
