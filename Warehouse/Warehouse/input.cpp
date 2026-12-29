// input.cpp
#include "input.h"
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>

// If the input is closed (Ctrl+Z) no more input can come, so asking again
// would loop forever. We stop the program instead.
static void stopIfInputClosed()
{
    if (cin.eof())
    {
        cout << "\nInput closed. Goodbye.\n";
        exit(0);
    }
}

// Removes spaces and tabs from both ends.
static string trim(const string& text)
{
    int first = 0;
    int last = (int)text.length() - 1;
    while (first <= last && (text[first] == ' ' || text[first] == '\t' || text[first] == '\r'))
    {
        first++;
    }
    while (last >= first && (text[last] == ' ' || text[last] == '\t' || text[last] == '\r'))
    {
        last--;
    }
    return text.substr(first, last - first + 1);
}

// Reads one number and the rest of its line.
// Returns false for "abc", and also for "5abc" because of the extra text.
template <class T>
static bool readNumber(T& value)
{
    cin >> value;
    if (cin.fail())
    {
        stopIfInputClosed();
        cin.clear();                                            // remove the error state
        cin.ignore(numeric_limits<streamsize>::max(), '\n');    // throw away the wrong line
        return false;
    }

    string rest;
    getline(cin, rest);
    return trim(rest) == "";
}

int readInt(const string& prompt, int minValue, int maxValue)
{
    int value = 0;
    bool done = false;
    while (!done)
    {
        cout << prompt;
        if (!readNumber(value))
        {
            cout << "Please enter a whole number.\n";
        }
        else if (value < minValue || value > maxValue)
        {
            cout << "Please enter a number from " << minValue << " to " << maxValue << ".\n";
        }
        else
        {
            done = true;
        }
    }
    return value;
}

double readDouble(const string& prompt, double minValue, double maxValue)
{
    double value = 0;
    bool done = false;
    cout << fixed << setprecision(2);       // so 1000000 is not shown as 1e+06
    while (!done)
    {
        cout << prompt;
        if (!readNumber(value))
        {
            cout << "Please enter a number.\n";
        }
        else if (value < minValue || value > maxValue)
        {
            cout << "Please enter a number from " << minValue << " to " << maxValue << ".\n";
        }
        else
        {
            done = true;
        }
    }
    return value;
}

// size is the size of the char array, so the text can have size - 1 letters.
string readText(const string& prompt, int size)
{
    string text;
    bool done = false;
    while (!done)
    {
        cout << prompt;
        getline(cin, text);
        if (cin.fail())
        {
            stopIfInputClosed();
            cin.clear();
        }

        text = trim(text);
        if (text == "")
        {
            cout << "This can not be empty.\n";
        }
        else if ((int)text.length() > size - 1)
        {
            cout << "Too long. The maximum is " << size - 1 << " letters.\n";
        }
        else
        {
            done = true;
        }
    }
    return text;
}

bool readYesNo(const string& prompt)
{
    string answer = readText(prompt + " (y/n): ", 10);
    while (answer != "y" && answer != "Y" && answer != "n" && answer != "N")
    {
        cout << "Please enter y or n.\n";
        answer = readText(prompt + " (y/n): ", 10);
    }
    return answer == "y" || answer == "Y";
}
