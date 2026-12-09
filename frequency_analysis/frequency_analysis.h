#ifndef FREQUENCY_ANALYSIS_H
#define FREQUENCY_ANALYSIS_H

#include <iostream>
#include <string>
#include <unordered_map>
using namespace std;

// Function declarations
unordered_map<char, int> calculateFrequency(const string& text);
void displayFrequency(const unordered_map<char, int>& frequency);

#endif