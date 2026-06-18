#ifndef INSTRUMENTS
#define INSTRUMENTS

#include <string>

using namespace std;

struct MarketQuote {
    int maturityDays = 0;
    double cashRate = 0.0;     // Stored as decimal, e.g. 3.64% -> 0.0364
    double parSwapRate = 0.0;  // Stored as decimal, e.g. 3.55% -> 0.0355
};

struct SwapInstrument {
    double notional = 100.0;
    double fixedRate = 0.0;  // Stored as decimal, e.g. 6% -> 0.06
    int maturityDays = 0;
    int fixedFrequencyDays = 0;
    int floatingFrequencyDays = 0;
};

#endif
