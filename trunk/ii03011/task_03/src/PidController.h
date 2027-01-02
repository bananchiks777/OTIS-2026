#ifndef PID_CONTROLLER_H
#define PID_CONTROLLER_H

/**
 * @file PidController.h
 * @brief Дискретный ПИД-регулятор в инкрементной (скоростной) форме.
 */

class PidController {
public:
    PidController(double kp, double ki, double kd, double dt, double uMin, double uMax);
    double update(double e);
    void reset(double u0 = 0.0);

    double q0() const { return q0_; }
    double q1() const { return q1_; }
    double q2() const { return q2_; }
    double output() const { return u_; }

private:
    double q0_ = 0.0;
    double q1_ = 0.0;
    double q2_ = 0.0;
    double uMin_;
    double uMax_;
    double u_ = 0.0;
    double e1_ = 0.0;
    double e2_ = 0.0;
};

#endif
