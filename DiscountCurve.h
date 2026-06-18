#ifndef DISCOUNT_CURVE_H
#define DISCOUNT_CURVE_H

#include <vector>

#include "Instruments.h"

using namespace std;

struct CurvePoint {
    int days = 0;
    double discountFactor = 1.0;
};

class DiscountCurve {
   public:
    // build discount curve from observed cash deposit ratess
    static vector<CurvePoint> buildCashCurve(
        const vector<MarketQuote>& marketQuotes);

    // Build discount curve to match observed market par swap rates
    static vector<CurvePoint> buildSwapCurve(
        const vector<MarketQuote>& marketQuotes, int interpolationMethod);

    // Interpolation methods
    static double linearInterpolation(const vector<CurvePoint>& curve,
                                      int days);
    static double averagedQuadraticInterpolation(
        const vector<CurvePoint>& curve, int days);

    // General utility functions
    static double dayCountFraction(int startDays, int endDays);
    static double getDiscountFactor(const vector<CurvePoint>& curve, int days,
                                    int interpolationMethod);
    // Sum(DF * DCF) for fixed leg payments
    static double fixedLegAnnuity(const vector<CurvePoint>& curve,
                                  int maturityDays,
                                  int paymentFrequencyDays,
                                  int interpolationMethod);
    // Par swap rate implied by a curve
    static double parSwapRate(const vector<CurvePoint>& curve, int maturityDays,
                              int paymentFrequencyDays,
                              int interpolationMethod);
                              
    static int findInterval(const vector<CurvePoint>& curve, int days);
   private:
    // helper functions
    static double cashDiscountFactor(int maturityDays, double cashRate);
    static double swapDiscountFactor(const vector<CurvePoint>& curve,
                                          int maturityDays,
                                          double marketSwapRate,
                                          int interpolationMethod);
};

#endif
