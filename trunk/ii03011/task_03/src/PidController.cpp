#include "PidController.h"
#include <algorithm>
#include <stdexcept>

PidController::PidController(double kp, double ki, double kd, double dt,
                             double uMin, double uMax)
    : uMin_(uMin), uMax_(uMax)
{
    if (dt <= 0.0) throw std::invalid_argument("dt must be > 0");
    if (uMin >= uMax) throw std::invalid_argument("uMin must be < uMax");
    q0_ = kp + ki * dt + kd / dt;
    q1_ = -kp - 2.0 * kd / dt;
    q2_ = kd / dt;
}

double PidController::update(double e)
{
    const double du = q0_ * e + q1_ * e1_ + q2_ * e2_;
    const double u = std::clamp(u_ + du, uMin_, uMax_);
    e2_ = e1_;
    e1_ = e;
    u_ = u;
    return u;
}

void PidController::reset(double u0)
{
    u_ = u0;
    e2_ = 0.0;
    e1_ = 0.0;
}
