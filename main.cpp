#include <iostream>
#include <string>
#include <vector>

#include "DiscountCurve.h"
#include "InputReader.h"
#include "Instruments.h"
#include "OutputWriter.h"
#include "RiskEngine.h"
#include "SwapPricer.h"

using namespace std;

int main() {
    const string inputFile = "input.csv";

    // inputs to extract
    vector<MarketQuote> marketQuotes;
    int queryTimeDays = 0;
    SwapInstrument newSwapInstrument;

    // call input reader
    try {
        InputReader::readInput(inputFile, marketQuotes, queryTimeDays,
                               newSwapInstrument);
    } catch (const exception& error) {
        cerr << "Input error: " << error.what() << '\n';
        return 1;
    }

    // can derive points of discount curve directly from cash rates
    vector<CurvePoint> cashCurve = DiscountCurve::buildCashCurve(marketQuotes);
    double cashL = DiscountCurve::linearInterpolation(cashCurve, queryTimeDays);
    double cashAQ =
        DiscountCurve::averagedQuadraticInterpolation(cashCurve, queryTimeDays);

    // must interpolate discount curve when using par swap rates
    vector<CurvePoint> swapCurveL =
        DiscountCurve::buildSwapCurve(marketQuotes, 0);
    vector<CurvePoint> swapCurveAQ =
        DiscountCurve::buildSwapCurve(marketQuotes, 1);
    double swapL =
        DiscountCurve::linearInterpolation(swapCurveL, queryTimeDays);
    double swapAQ = DiscountCurve::averagedQuadraticInterpolation(
        swapCurveAQ, queryTimeDays);

    OutputWriter::writeQ1Output("output.csv", cashL, cashAQ, swapL, swapAQ);

    // Q2.1

    // PV values for all 4 cases
    double cashCurvePVLinear = SwapPricer::swapPV(newSwapInstrument, cashCurve, 0);
    double cashCurvePVAQ = SwapPricer::swapPV(newSwapInstrument, cashCurve, 1);
    double swapCurvePVLinear = SwapPricer::swapPV(newSwapInstrument, swapCurveL, 0);
    double swapCurvePVAQ = SwapPricer::swapPV(newSwapInstrument, swapCurveAQ, 1);

    // par swap rates for all 4 cases
    double cashCurveParLinear = DiscountCurve::parSwapRate(cashCurve, newSwapInstrument.maturityDays,
                                                           newSwapInstrument.fixedFrequencyDays, 0);
    double cashCurveParAQ = DiscountCurve::parSwapRate(cashCurve, newSwapInstrument.maturityDays,
                                                       newSwapInstrument.fixedFrequencyDays, 1);

    double swapCurveParLinear = DiscountCurve::parSwapRate(swapCurveL, newSwapInstrument.maturityDays,
                                                           newSwapInstrument.fixedFrequencyDays, 0);
    double swapCurveParAQ = DiscountCurve::parSwapRate(swapCurveAQ, newSwapInstrument.maturityDays,
                                                       newSwapInstrument.fixedFrequencyDays, 1);
    OutputWriter::writeQ2_1Output(
        "output.csv", cashCurvePVLinear, cashCurvePVAQ, swapCurvePVLinear,
        swapCurvePVAQ, cashCurveParLinear, cashCurveParAQ, swapCurveParLinear,
        swapCurveParAQ);

    // Q2.2: quote risk factor vectors
    vector<double> cashCurveRiskLinear = RiskEngine::quoteRiskFactors(
        newSwapInstrument, cashCurve, marketQuotes, 0, 0);
    vector<double> cashCurveRiskQuadratic = RiskEngine::quoteRiskFactors(
        newSwapInstrument, cashCurve, marketQuotes, 1, 0);
    vector<double> swapCurveRiskLinear = RiskEngine::quoteRiskFactors(
        newSwapInstrument, swapCurveL, marketQuotes, 0, 1);
    vector<double> swapCurveRiskQuadratic = RiskEngine::quoteRiskFactors(
        newSwapInstrument, swapCurveAQ, marketQuotes, 1, 1);

    OutputWriter::writeQ2_2Output("output.csv", cashCurveRiskLinear,
                                  cashCurveRiskQuadratic, swapCurveRiskLinear,
                                  swapCurveRiskQuadratic);

    return 0;
}
