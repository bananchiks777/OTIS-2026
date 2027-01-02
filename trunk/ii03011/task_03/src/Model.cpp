#include "Model.h"
#include <cmath>

Model11::Model11(double a, double b)
    : feedback_(a), inputGain_(b)
{
}

double Model11::calculate(double y, double u)
{
    return feedback_ * y + inputGain_ * u;
}

Model25::Model25(double a, double b)
    : feedback_(a), inputGain_(b)
{
}

double Model25::calculate(double y, double u)
{
    // sign(u) * (1 - exp(-|u|)) в форме, которая не теряет точность при малых u
    const double saturated = std::copysign(-std::expm1(-std::fabs(u)), u);
    return feedback_ * y + inputGain_ * saturated;
}

Model39::Model39(double b, double h)
    : stepGain_(h * b)
{
}

double Model39::calculate(double y, double u)
{
    return y + stepGain_ * std::tanh(u);
}
