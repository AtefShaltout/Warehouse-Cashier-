// input.h : every input from the user goes through these functions.
#ifndef INPUT_H
#define INPUT_H

#include <string>
using namespace std;

int readInt(const string& prompt, int minValue, int maxValue);
double readDouble(const string& prompt, double minValue, double maxValue);
string readText(const string& prompt, int size);
bool readYesNo(const string& prompt);

#endif
