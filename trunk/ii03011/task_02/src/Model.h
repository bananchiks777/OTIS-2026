#pragma once

#include <vector>

struct Sample {
    double x = 0.0;
    double y = 0.0;
};

class LeastSquaresEstimator {
public:
    LeastSquaresEstimator() = default;
    ~LeastSquaresEstimator() = default;

    bool fit(const std::vector<Sample>& data);
    double getA() const { return a_; }
    double getB() const { return b_; }
    double getH() const { return h_; }

private:
    double a_ = 0.0;
    double b_ = 0.0;
    double h_ = 0.0;
};
