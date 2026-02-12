#ifndef SCREENREADER_H
#define SCREENREADER_H

#include <windows.h>
#include <vector>
#include <string>

class ScreenReader {
public:
    ScreenReader();
    ~ScreenReader();

    std::vector<std::string> detectHoleCardSuits();
    //WIP
};

#endif
