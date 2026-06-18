#include "SwapPricer.h"

using namespace std;

// F(t1, t2) = (DF(t1)/DF(t2) - 1) / DCF(t1, t2)
double SwapPricer::forwardRate(const vector<CurvePoint>& curve, int startDays,
                               int endDays, int interpolationMethod) {
    double dfStart = DiscountCurve::getDiscountFactor(curve, startDays, interpolationMethod);
    double dfEnd = DiscountCurve::getDiscountFactor(curve, endDays, interpolationMethod);
    double dcf = DiscountCurve::dayCountFraction(startDays, endDays);
    return (dfStart / dfEnd - 1.0) / dcf;
}

// Difference in fixed and floating leg using discount curve
double SwapPricer::swapPV(const SwapInstrument& swap,
                          const vector<CurvePoint>& curve,
                          int interpolationMethod) {
    double fixedPV = swap.notional * swap.fixedRate *
                     DiscountCurve::fixedLegAnnuity(curve, swap.maturityDays,
                                                    swap.fixedFrequencyDays,
                                                    interpolationMethod);

    double dfMaturity = DiscountCurve::getDiscountFactor(
        curve, swap.maturityDays, interpolationMethod);

    double floatingPV = swap.notional * (1.0 - dfMaturity);

    // fixed-rate payer
    return floatingPV - fixedPV;
}

vector<double> SwapPricer::riskVector(const SwapInstrument& swap,
                                      const vector<MarketQuote>& marketQuotes,
                                      int interpolationMethod,
                                      bool useSwapCurve) {
    // Q2.2 not implemented yet

    return vector<double>(marketQuotes.size(), 0.0);
}