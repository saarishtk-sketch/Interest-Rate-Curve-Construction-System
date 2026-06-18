#ifndef INPUT_READER_H
#define INPUT_READER_H

#include <string>
#include <vector>

#include "Instruments.h"

using namespace std;

class InputReader {
   public:
    static void readInput(const string& fileName,
                          vector<MarketQuote>& marketQuotes, int& queryTimeDays,
                          SwapInstrument& newSwapInstrument);
};

#endif
