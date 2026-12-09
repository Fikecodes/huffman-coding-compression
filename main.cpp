#include "frequency_analysis/frequency_analysis.h"

int main() {
    string text;

    cout << "Enter text: ";
    getline(cin, text);

    unordered_map<char, int> frequency = calculateFrequency(text);

    displayFrequency(frequency);

    return 0;
}