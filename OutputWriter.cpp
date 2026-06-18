#include <algorithm>
#include <fstream>
#include <iomanip>

#include "OutputWriter.h"

using namespace std;

void OutputWriter::writeQ1Output(const string& fileName, double cashLinear,
                                 double cashAveragedQuadratic,
                                 double swapLinear,
                                 double swapAveragedQuadratic) {
    ofstream fout(fileName);

    fout << fixed << setprecision(10) << cashLinear << ","
         << cashAveragedQuadratic << "," << swapLinear << ","
         << swapAveragedQuadratic << "\n";
}

void OutputWriter::writeQ2_1Output(const string& fileName,

                                   double pvCashLinear, double pvCashAQ,
                                   double pvSwapLinear, double pvSwapAQ,

                                   double parCashLinear, double parCashAQ,
                                   double parSwapLinear, double parSwapAQ) {
    ofstream output(fileName, ios::app);

    if (!output) throw runtime_error("Unable to open output file.");

    output << fixed << setprecision(10);

    // Row 2 : PVs
    output << pvCashLinear << ',' << pvCashAQ << ',' << pvSwapLinear << ','
           << pvSwapAQ << '\n';

    // Row 3 : Par swap rates
    output << parCashLinear << ',' << parCashAQ << ',' << parSwapLinear << ','
           << parSwapAQ << '\n';
}

void OutputWriter::writeQ2_2Output(const string& fileName,
                                   const vector<double>& cashCurveRiskLinear,
                                   const vector<double>& cashCurveRiskQuadratic,
                                   const vector<double>& swapCurveRiskLinear,
                                   const vector<double>& swapCurveRiskQuadratic) {
    ofstream output(fileName, ios::app);

    if (!output) throw runtime_error("Unable to open output file.");

    output << fixed << setprecision(10);

    size_t rows = cashCurveRiskLinear.size();
    rows = max(rows, cashCurveRiskQuadratic.size());
    rows = max(rows, swapCurveRiskLinear.size());
    rows = max(rows, swapCurveRiskQuadratic.size());

    for (size_t i = 0; i < rows; ++i) {
        if (i < cashCurveRiskLinear.size())
            output << cashCurveRiskLinear[i];
        else
            output << "";
        output << ',';

        if (i < cashCurveRiskQuadratic.size())
            output << cashCurveRiskQuadratic[i];
        else
            output << "";
        output << ',';

        if (i < swapCurveRiskLinear.size())
            output << swapCurveRiskLinear[i];
        else
            output << "";
        output << ',';

        if (i < swapCurveRiskQuadratic.size())
            output << swapCurveRiskQuadratic[i];
        else
            output << "";

        output << '\n';
    }
}
