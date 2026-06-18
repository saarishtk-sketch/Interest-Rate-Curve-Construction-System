#include "RiskEngine.h"
#include <stdexcept>

// Q2.2: Calculate PnL sensitivities to market quotes
vector<double> RiskEngine::quoteRiskFactors(const SwapInstrument& swap, 
                                            const vector<CurvePoint>& curve,
                                            const vector<MarketQuote>& marketQuotes,
                                            int interpolationMethod, int curveType) {
    try {
        // Chain rule: dPV/dQuote = dPV/dDF * dDF(payment)/dDF(node) * dDF(node)/dQuote
        vector<double> pvDdf = paymentDFPresentValueSensitivity(swap);
        vector<vector<double>> payToNode = paymentToNodeJacobian(swap, curve, interpolationMethod);

        int P = (int)pvDdf.size();
        int N = (int)curve.size();

        vector<double> pvDnode(N, 0.0);
        for (int n = 0; n < N; ++n) {
            double sum = 0.0;
            for (int p = 0; p < P; ++p) {
                sum += pvDdf[p] * payToNode[p][n];
            }
            pvDnode[n] = sum;
        }

        vector<vector<double>> nodeDquote = marketQuoteDFSensitivity(curve, curveType, marketQuotes);

        int Q = nodeDquote.size() > 0 ? (int)nodeDquote[0].size() : 0;
        vector<double> riskFactorsLocal(Q, 0.0);

        for (int q = 0; q < Q; ++q) {
            double sum = 0.0;
            for (int n = 0; n < N; ++n) {
                sum += pvDnode[n] * nodeDquote[n][q];
            }
            riskFactorsLocal[q] = sum;
        }

        return riskFactorsLocal;
    } catch (...) {
        throw runtime_error("quoteRiskFactors: computation failed");
    }
}

// dPV / dDF(payment date)
vector<double> RiskEngine::paymentDFPresentValueSensitivity(const SwapInstrument& swap) {
    double N = swap.notional;
    double r = swap.fixedRate;

    vector<double> sensitivities;

    int prev = 0;
    for (int days = swap.fixedFrequencyDays; days < swap.maturityDays; days += swap.fixedFrequencyDays) {
        double dcf = DiscountCurve::dayCountFraction(prev, days);
        sensitivities.push_back(-N * r * dcf);
        prev = days;
    }

    // final payment at maturity
    {
        int days = swap.maturityDays;
        double dcf = DiscountCurve::dayCountFraction(prev, days);
        sensitivities.push_back(-N * r * dcf - N);
    }

    return sensitivities;
}

// dDF(payment date) / dDF(curve node)
// rows = payment dates, cols = curve nodes
vector<vector<double>> RiskEngine::paymentToNodeJacobian(const SwapInstrument& swap, 
                                                         const vector<CurvePoint>& curve,
                                                         int interpolationMethod) {
    switch (interpolationMethod) {
        case 0:
            return linearJacobian(swap, curve);
        case 1:
            return quadraticJacobian(swap, curve);
        default:
            throw runtime_error("Invalid interpolation method.");
    }
}

// helper for linear weight assignment (DRY)
static void addLinearWeights(vector<double>& row, const vector<CurvePoint>& curve,
                             int days, double df, int index) {
    double x1 = curve[index].days;
    double x2 = curve[index + 1].days;
    double w1 = (double)(x2 - days) / (x2 - x1);
    double w2 = (double)(days - x1) / (x2 - x1);

    row[index] = w1 * df / curve[index].discountFactor;
    row[index + 1] = w2 * df / curve[index + 1].discountFactor;
}

// Linear interpolation Jacobian
vector<vector<double>> RiskEngine::linearJacobian(
    const SwapInstrument& swap, const vector<CurvePoint>& curve) {
    int numNodes = curve.size();

    vector<int> paymentDates;

    for (int paymentDate = swap.fixedFrequencyDays;
         paymentDate < swap.maturityDays;
         paymentDate += swap.fixedFrequencyDays) {
        paymentDates.push_back(paymentDate);
    }

    paymentDates.push_back(swap.maturityDays);

    int numPayments = paymentDates.size();

    vector<vector<double>> jacobian(numPayments, vector<double>(numNodes, 0.0));

    for (int payment = 0; payment < numPayments; payment++) {
        int days = paymentDates[payment];

        double df = DiscountCurve::linearInterpolation(curve, days);

        int index = DiscountCurve::findInterval(curve, days);

        // update using shared linear-weight helper
        addLinearWeights(jacobian[payment], curve, days, df, index);
    }

    return jacobian;
}

// Quadratic interpolation Jacobian
double quadraticWeight(int days, int nodeDays, int other1Days, int other2Days) {
    return (double)(days - other1Days) * (days - other2Days) /
           ((double)(nodeDays - other1Days) * (nodeDays - other2Days));
}

void addQuadraticWeights(vector<double>& row, const vector<CurvePoint>& curve,
                         int days, double df, int a, int b, int c) {
    row[a] += quadraticWeight(days, curve[a].days, curve[b].days, curve[c].days) *
              df / curve[a].discountFactor;

    row[b] += quadraticWeight(days, curve[b].days, curve[a].days, curve[c].days) *
              df / curve[b].discountFactor;

    row[c] += quadraticWeight(days, curve[c].days, curve[a].days, curve[b].days) * 
              df / curve[c].discountFactor;
}

vector<vector<double>> RiskEngine::quadraticJacobian(const SwapInstrument& swap, 
                                                     const vector<CurvePoint>& curve) {
    int numNodes = curve.size();

    vector<int> paymentDates;

    for (int paymentDate = swap.fixedFrequencyDays; paymentDate < swap.maturityDays; paymentDate += swap.fixedFrequencyDays)
        paymentDates.push_back(paymentDate);

    //stub for final payment date
    paymentDates.push_back(swap.maturityDays);

    int numPayments = paymentDates.size();

    vector<vector<double>> jacobian(numPayments, vector<double>(numNodes, 0.0));

    for (int payment = 0; payment < numPayments; payment++) {
        int days = paymentDates[payment];
        double df = DiscountCurve::averagedQuadraticInterpolation(curve, days);

        int index = DiscountCurve::findInterval(curve, days);

        if (numNodes < 3 || index <= 0) {
            addLinearWeights(jacobian[payment], curve, days, df, index);
            continue;
        }

        if (index + 2 < numNodes) {
            addQuadraticWeights(jacobian[payment], curve, days, df / 2.0, index,
                                index + 1, index + 2);
            addQuadraticWeights(jacobian[payment], curve, days, df / 2.0, index - 1,
                                index, index + 1);
        }
        else {
            addQuadraticWeights(jacobian[payment], curve, days, df, index - 1,
                                index, index + 1);
        }
    }

    return jacobian;
}

// dDF(node) / dQuote
vector<vector<double>> RiskEngine::marketQuoteDFSensitivity(const vector<CurvePoint>& curve, int curveType,
                                                            const vector<MarketQuote>& marketQuotes) {
    switch (curveType) {
        case 0:
            return cashRateDFSensitivity(curve, marketQuotes);
        case 1:
            return swapRateDFSensitivity(curve, marketQuotes);
        default:
            throw runtime_error("Invalid curve type.");
    }
}

// Cash rate dDF/dQuote
vector<vector<double>> RiskEngine::cashRateDFSensitivity(const vector<CurvePoint>& curve, 
                                                         const vector<MarketQuote>& marketQuotes) {
    int n = curve.size();

    vector<vector<double>> sensitivity(n, vector<double>(n, 0.0));

    for (int i = 0; i < n; i++) {
        double dcf = DiscountCurve::dayCountFraction(0, curve[i].days);
        double df = curve[i].discountFactor;

        sensitivity[i][i] = -dcf * df * df;
    }

    return sensitivity;
}

// Swap rate dDF/dQuote
vector<vector<double>> RiskEngine::swapRateDFSensitivity(const vector<CurvePoint>& curve,
                                                    const vector<MarketQuote>& marketQuotes) {
    int n = curve.size();

    vector<vector<double>> sensitivity(n, vector<double>(n, 0.0));

    for (int i = 0; i < n; i++) {
        double parRate = marketQuotes[i].parSwapRate;

        double dcf_i;

        if (i == 0) {
            dcf_i = DiscountCurve::dayCountFraction(0, curve[i].days);
        } else {
            dcf_i = DiscountCurve::dayCountFraction(curve[i - 1].days,
                                                    curve[i].days);
        }

        double annuity = 0.0;

        for (int k = 0; k < i; k++) {
            double dcf_k;

            if (k == 0) {
                dcf_k = DiscountCurve::dayCountFraction(0, curve[k].days);
            } else {
                dcf_k = DiscountCurve::dayCountFraction(curve[k - 1].days,
                                                        curve[k].days);
            }

            annuity += dcf_k * curve[k].discountFactor;
        }

        // diagonal term:
        // dDF_i / d(parRate_i)

        sensitivity[i][i] = -(annuity + dcf_i) /
                            ((1.0 + parRate * dcf_i) * (1.0 + parRate * dcf_i));

        // lower triangular terms:
        // dDF_i / d(parRate_j)

        for (int j = 0; j < i; j++) {
            double sum = 0.0;

            for (int k = 0; k < i; k++) {
                double dcf_k;

                if (k == 0) {
                    dcf_k = DiscountCurve::dayCountFraction(0, curve[k].days);
                } else {
                    dcf_k = DiscountCurve::dayCountFraction(curve[k - 1].days,
                                                            curve[k].days);
                }

                sum += dcf_k * sensitivity[k][j];
            }

            sensitivity[i][j] = -parRate / (1.0 + parRate * dcf_i) * sum;
        }
    }

    return sensitivity;
}
