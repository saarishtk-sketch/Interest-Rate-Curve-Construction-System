#include <cmath>
#include <stdexcept>

#include "DiscountCurve.h"

using namespace std;

// General helper functions
double DiscountCurve::cashDiscountFactor(int maturityDays, double cashRate) {
    return 1.0 / (1.0 + cashRate * maturityDays / 360.0);
}

int DiscountCurve::findInterval(const vector<CurvePoint>& curve, int days) {
    for (int i = 0; i + 1 < (int)curve.size(); i++) {
        if (days >= curve[i].days && days <= curve[i + 1].days) {
            return i;
        }
    }
    // to extrapolate after end of curve
    return (int)curve.size() - 2;
}

double DiscountCurve::dayCountFraction(int startDays, int endDays) {
    return (endDays - startDays) / 360.0;
}

// Interpolation method functions:

// Logarithmic linear interpolation
double DiscountCurve::linearInterpolation(const vector<CurvePoint>& curve,
                                          int days) {
    // Exact discount factor available
    for (int i = 0; i < (int)curve.size(); i++)
        if (curve[i].days == days) return curve[i].discountFactor;

    if (curve.size() < 2)
        throw runtime_error("Cannot interpolate with fewer than two points.");

    int index = findInterval(curve, days);

    double x = days;
    double x1 = curve[index].days;
    double x2 = curve[index + 1].days;
    double y1 = log(curve[index].discountFactor);
    double y2 = log(curve[index + 1].discountFactor);

    double logDiscountFactor = y1 + (y2 - y1) * (x - x1) / (x2 - x1);

    return exp(logDiscountFactor);
}

// Averaged quadratic interpolation
double quadraticHelper(const CurvePoint& first, const CurvePoint& second,
                       const CurvePoint& third, int days) {
    double x = days;

    double x1 = first.days;
    double x2 = second.days;
    double x3 = third.days;
    double y1 = log(first.discountFactor);
    double y2 = log(second.discountFactor);
    double y3 = log(third.discountFactor);

    // simplified formula for avg. quadratic interpolation
    double term1 = y1 * (x - x2) * (x - x3) / ((x1 - x2) * (x1 - x3));
    double term2 = y2 * (x - x1) * (x - x3) / ((x2 - x1) * (x2 - x3));
    double term3 = y3 * (x - x1) * (x - x2) / ((x3 - x1) * (x3 - x2));

    return term1 + term2 + term3;
}

double DiscountCurve::averagedQuadraticInterpolation(
    const vector<CurvePoint>& curve, int days) {
    int index = findInterval(curve, days);

    if (curve.size() < 3 || index <= 0) return linearInterpolation(curve, days);

    double term1 =
        quadraticHelper(curve[index - 1], curve[index], curve[index + 1], days);

    if (index + 2 >= (int)curve.size()) return exp(term1);
    double term2 =
        quadraticHelper(curve[index], curve[index + 1], curve[index + 2], days);

    return exp((term1 + term2) / 2.0);
}

// Define more interpolation methods here

// Get discount factor from given discount curve
double DiscountCurve::getDiscountFactor(const vector<CurvePoint>& curve,
                                        int days, int interpolationMethod) {
    if (days == 0) return 1.0;

    // check if exact df is available in the curve already
    for (int i = 0; i < (int)curve.size(); i++)
        if (curve[i].days == days) return curve[i].discountFactor;

    // interpolate if exact not available
    switch (interpolationMethod) {
        case 0:
            return DiscountCurve::linearInterpolation(curve, days);
        case 1:
            return DiscountCurve::averagedQuadraticInterpolation(curve, days);

        default:
            throw runtime_error("Invalid interpolation method called.");
    }
}

//summation of DF * DCF for fixed leg payments
double DiscountCurve::fixedLegAnnuity(const vector<CurvePoint>& curve,
                                      int maturityDays,
                                      int paymentFrequencyDays,
                                      int interpolationMethod) {
    double annuity = 0.0;
    int lastPaymentDate = 0;

    for (int paymentDate = paymentFrequencyDays; paymentDate < maturityDays;
         paymentDate += paymentFrequencyDays) {
        double df = getDiscountFactor(curve, paymentDate, interpolationMethod);

        double dcf = dayCountFraction(lastPaymentDate, paymentDate);

        annuity += dcf * df;

        lastPaymentDate = paymentDate;
    }

    double dfMaturity =
        getDiscountFactor(curve, maturityDays, interpolationMethod);

    double dcfMaturity = dayCountFraction(lastPaymentDate, maturityDays);

    annuity += dcfMaturity * dfMaturity;

    return annuity;
}

// Par swap rate implied by a curve
double DiscountCurve::parSwapRate(const vector<CurvePoint>& curve,
                                  int maturityDays, int paymentFrequencyDays,
                                  int interpolationMethod) {
    double annuity = fixedLegAnnuity(curve, maturityDays, paymentFrequencyDays,
                                     interpolationMethod);

    double dfMaturity =
        getDiscountFactor(curve, maturityDays, interpolationMethod);

    return (1.0 - dfMaturity) / annuity;
}


// Solve for discount factor that matches market par swap rate
double DiscountCurve::swapDiscountFactor(const vector<CurvePoint>& curve,
                                              int maturityDays,
                                              double marketSwapRate,
                                              int interpolationMethod) {
    double low = 0.0;
    double high = 5.0;

    double eps = 1e-10;

    while (high - low > eps) {
        double mid = low + (high - low) / 2.0;

        vector<CurvePoint> trialCurve = curve;

        // add new maturity to discount factor curve
        trialCurve.push_back({maturityDays, mid});

        // check if df at maturity matches with marketswaprate
        double trialRate = DiscountCurve::parSwapRate(trialCurve, maturityDays,
                                                      180, interpolationMethod);

        if (trialRate > marketSwapRate)
            low = mid;
        else
            high = mid;
    }

    // return expected df at maturity according to market rates
    return low + (high - low) / 2.0;
}

// Build discount curve from observed cash deposit rates
vector<CurvePoint> DiscountCurve::buildCashCurve(
    const vector<MarketQuote>& marketQuotes) {
    vector<CurvePoint> curve;

    for (int i = 0; i < (int)marketQuotes.size(); i++) {
        CurvePoint point;
        point.days = marketQuotes[i].maturityDays;
        point.discountFactor = cashDiscountFactor(marketQuotes[i].maturityDays,
                                                  marketQuotes[i].cashRate);

        curve.push_back(point);
    }

    return curve;
}

// Build discount curve to match observed market par swap rates
vector<CurvePoint> DiscountCurve::buildSwapCurve(
    const vector<MarketQuote>& marketQuotes, int interpolationMethod) {
    vector<CurvePoint> curve;

    for (int i = 0; i < (int)marketQuotes.size(); i++) {
        int maturityDays = marketQuotes[i].maturityDays;
        double parRate = marketQuotes[i].parSwapRate;

        CurvePoint point;
        point.days = maturityDays;

        // get df using interpolation (linear for <6m)
        if (maturityDays <= 180) {
            point.discountFactor = cashDiscountFactor(maturityDays, parRate);
        } else {
            point.discountFactor = DiscountCurve::swapDiscountFactor(
                curve, maturityDays, parRate, interpolationMethod);
        }

        curve.push_back(point);
    }

    return curve;
}
