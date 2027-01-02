#include "StabilityAnalyzer.h"
#include <cmath>

namespace stability {

bool isPoleStable(double pole)
{
    return std::fabs(pole) < 1.0;
}

double poleOfModel11(double a) { return a; }
double poleOfModel25(double a) { return a; }
double poleOfModel39() { return 1.0; }

bool reportInstability(const std::string& modelName, double pole, std::ostream& out)
{
    if (isPoleStable(pole))
        return false;

    out << "WARNING: model " << modelName << " is not stable (|z| = "
        << std::fabs(pole) << " >= 1)\n";
    return true;
}

}  // namespace stability
