#ifndef SWAP_PRICER_H
#define SWAP_PRICER_H

#include <vector>

#include "DiscountCurve.h"
#include "Instruments.h"

using namespace std;

class SwapPricer {
   public:
    // Calculate the present value of a swap using the given discount curve
    static double swapPV(const SwapInstrument& swap,
                         const vector<CurvePoint>& curve,
                         int interpolationMethod);

    // Calculate the risk vector of a swap using the given discount curve
    static vector<double> riskVector(const SwapInstrument& swap,
                                     const vector<MarketQuote>& marketQuotes,
                                     int interpolationMethod,
                                     bool useSwapCurve);

   private:
    static double forwardRate(const vector<CurvePoint>& curve, int startDays,
                              int endDays, int interpolationMethod);
};

#endif