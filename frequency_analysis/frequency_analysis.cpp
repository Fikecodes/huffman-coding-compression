#include "frequency_analysis.h"

unordered_map<char, int> calculateFrequency(const string& text) {
    unordered_map<char, int> frequency;

    for (char ch : text) {
        frequency[ch]++;
    }

    return frequency;
}

void displayFrequency(const unordered_map<char, int>& frequency) {
    cout << "\nCharacter Frequencies:\n";
    cout << "----------------------\n";

    for (const auto& pair : frequency) {
        if (pair.first == ' ') {
            cout << "[Space] : " << pair.second << endl;
        } else {
            cout << pair.first << " : " << pair.second << endl;
        }
    }
}