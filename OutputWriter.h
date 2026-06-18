#ifndef OUTPUT_WRITER_H
#define OUTPUT_WRITER_H

#include <string>
#include <vector>

using namespace std;

class OutputWriter {
   public:
    static void writeQ1Output(const string& fileName, double cashLinear,
                              double cashAveragedQuadratic, double swapLinear,
                              double swapAveragedQuadratic);

    static void writeQ2_1Output(const string& fileName,

                              double cashCurvePVLinear, double cashCurvePVAQ,
                              double swapCurvePVLinear, double swapCurvePVAQ,

                              double cashCurveParLinear, double cashCurveParAQ,
                              double swapCurveParLinear, double swapCurveParAQ);

    static void writeQ2_2Output(
        const string& fileName,
        const vector<double>& cashCurveRiskLinear,
        const vector<double>& cashCurveRiskQuadratic,
        const vector<double>& swapCurveRiskLinear,
        const vector<double>& swapCurveRiskQuadratic);
};

#endif
