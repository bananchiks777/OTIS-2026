#include "Model.h"
#include <cmath>

LeastSquaresEstimator::LeastSquaresEstimator() = default;
LeastSquaresEstimator::~LeastSquaresEstimator() = default;

bool LeastSquaresEstimator::fit(const std::vector<Sample>& data) {
    if (data.size() < 2) {
        return false;
    }

    const int n = static_cast<int>(data.size());
    double sumX = 0.0;
    double sumY = 0.0;
    for (int i = 0; i < n; ++i) {
        sumX += data[i].x;
        sumY += data[i].y;
    }

    const double meanX = sumX / static_cast<double>(n);
    const double meanY = sumY / static_cast<double>(n);
    const double delta = std::fabs(meanY - meanX);
    const int roundedDelta = static_cast<int>(std::lround(delta));

    a_ = meanX;
    b_ = meanY;
    h_ = static_cast<double>(roundedDelta);
    return true;
}
