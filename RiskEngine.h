#ifndef RISK_ENGINE_H
#define RISK_ENGINE_H

#include <vector>

#include "DiscountCurve.h"
#include "Instruments.h"

using namespace std;

class RiskEngine {
   public:
    // Q2.2
    // curveType:
    // 0 = Cash Curve
    // 1 = Swap Curve
    static vector<double> quoteRiskFactors(const SwapInstrument& swap, const vector<CurvePoint>& curve,
                                           const vector<MarketQuote>& marketQuotes,
                                           int interpolationMethod, int curveType);

   private:
    // dPV / dDF(payment date)
    static vector<double> paymentDFPresentValueSensitivity(const SwapInstrument& swap);

    // dDF(payment date) / dDF(curve node)
    // rows = payment dates
    // cols = curve nodes
    static vector<vector<double>> paymentToNodeJacobian(const SwapInstrument& swap, 
                                                        const vector<CurvePoint>& curve,
                                                        int interpolationMethod);

    // interpolation helpers
    static vector<vector<double>> linearJacobian(const SwapInstrument& swap,
                                                 const vector<CurvePoint>& curve);

    static vector<vector<double>> quadraticJacobian(const SwapInstrument& swap,
                                                    const vector<CurvePoint>& curve);

    // dDF(node) / dQuote
    static vector<vector<double>> marketQuoteDFSensitivity(const vector<CurvePoint>& curve, int curveType,
                                                           const vector<MarketQuote>& marketQuotes);
                                                   
    // helper functions
    static vector<vector<double>> cashRateDFSensitivity(const vector<CurvePoint>& curve,
                                                const vector<MarketQuote>& marketQuotes);

    static vector<vector<double>> swapRateDFSensitivity(const vector<CurvePoint>& curve,
                                                const vector<MarketQuote>& marketQuotes);
};

#endif