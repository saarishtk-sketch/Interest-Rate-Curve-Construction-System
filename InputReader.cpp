#include "InputReader.h"

#include <fstream>
#include <stdexcept>

using namespace std;

int convertToDays(string text) {

    int number;
    try {
        number = stoi(text.substr(0, text.size() - 1));
    } catch (...) {
        throw runtime_error("Invalid maturity input.");
    }

    char unit = text.back();

    if (unit >= 'a' && unit <= 'z') //capitalise
        unit = unit - 'a' + 'A';

    if (unit == 'D')
        return number;

    if (unit == 'W')
        return number * 7;

    if (unit == 'M')
        return number * 30;

    if (unit == 'Y')
        return number * 360;

    throw runtime_error("Invalid maturity input.");
}

void InputReader::readInput(const string& fileName, vector<MarketQuote>& marketQuotes, 
                                int& queryTimeDays, SwapInstrument& newSwapInstrument) {

    ifstream input(fileName);

    int n;
    input >> n;

    //placeholder for parsing
    string s; 

    marketQuotes.resize(n);

    //input the table into marketQuotes vector
    for (int i = 0; i < n; i++) {

        input   >> s
                >> marketQuotes[i].cashRate
                >> marketQuotes[i].parSwapRate;

        marketQuotes[i].maturityDays = convertToDays(s);

        //convert percentages to multipliers
        marketQuotes[i].cashRate /= 100.0; 
        marketQuotes[i].parSwapRate /= 100.0;
    }


    //input for t (Q1)
    input >> queryTimeDays;

    //arbitrary
    newSwapInstrument.notional = 100.0;

    string a;
    string b;

    //input the expected results
    input   >> newSwapInstrument.fixedRate
            >> s >> a >> b;

    //convert percentages to multipliers
    newSwapInstrument.fixedRate /= 100.0;

    newSwapInstrument.maturityDays = convertToDays(s);
    newSwapInstrument.fixedFrequencyDays = convertToDays(a);
    newSwapInstrument.floatingFrequencyDays = convertToDays(b);
}
