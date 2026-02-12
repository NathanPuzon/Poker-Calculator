#include "ScreenReader.h"
#include <iostream>
using namespace std;

ScreenReader::ScreenReader() {
    // Constructor (nothing special needed)
}

vector<string> ScreenReader::detectHoleCardSuits() {
    vector<string> suitsDetected;
    HDC hScreen = GetDC(NULL);

    int xFirstCard = 920;
    int yFirstCard = 710;
    int xSecondCard = 960;
    int ySecondCard = 710;

    COLORREF colorFirst = GetPixel(hScreen, xFirstCard, yFirstCard);
    COLORREF colorSecond = GetPixel(hScreen, xSecondCard, ySecondCard);

    int r1 = GetRValue(colorFirst);
    int g1 = GetGValue(colorFirst);
    int b1 = GetBValue(colorFirst);

    if (r1 > 150 && g1 < 100 && b1 < 100)
        suitsDetected.push_back("Hearts");
    else if (g1 > 150 && r1 < 100 && b1 < 100)
        suitsDetected.push_back("Clubs");
    else if (b1 > 150 && r1 < 100 && g1 < 100)
        suitsDetected.push_back("Diamonds");
    else
        suitsDetected.push_back("Spades");

    int r2 = GetRValue(colorSecond);
    int g2 = GetGValue(colorSecond);
    int b2 = GetBValue(colorSecond);

    if (r2 > 150 && g2 < 100 && b2 < 100)
        suitsDetected.push_back("Hearts");
    else if (g2 > 150 && r2 < 100 && b2 < 100)
        suitsDetected.push_back("Clubs");
    else if (b2 > 150 && r2 < 100 && g2 < 100)
        suitsDetected.push_back("Diamonds");
    else
        suitsDetected.push_back("Spades");

    ReleaseDC(NULL, hScreen);

    return suitsDetected;
}