#include "Simulation.h"
#include "PidController.h"
#include <algorithm> 
#include <cmath>
#include <iomanip>
#include <ostream>
#include <stdexcept>

std::unique_ptr<Model> makePlant(PlantType type, double a, double b, double h)
{
    switch (type) {
    case PlantType::Linear:     return std::make_unique<Model11>(a, b);
    case PlantType::Nonlinear:  return std::make_unique<Model25>(a, b);
    case PlantType::Integrator: return std::make_unique<Model39>(b, h);
    }
    throw std::invalid_argument("unknown plant type");
}

SimResult runSimulation(const SimConfig& c)
{
    if (c.dt <= 0.0) throw std::invalid_argument("dt must be > 0");
    if (c.mode == SimMode::FixedSteps && c.n <= 0)
        throw std::invalid_argument("n must be > 0");
    if (c.mode == SimMode::UntilSettled &&
        (c.eps <= 0.0 || c.holdSteps < 1 || c.maxSteps <= 0))
        throw std::invalid_argument("eps > 0, holdSteps >= 1, maxSteps > 0 required");

    auto plant = makePlant(c.plant, c.a, c.b, c.dt);
    PidController pid(c.kp, c.ki, c.kd, c.dt, c.uMin, c.uMax);
    pid.reset(std::clamp(c.u0, c.uMin, c.uMax));

    SimResult res;
    double y = c.y0;
    int hold = 0;
    int limit = (c.mode == SimMode::FixedSteps) ? c.n : c.maxSteps;

    for (int k = 0; k < limit; k++) {
        double e = c.setpoint - y;
        double u = pid.update(e);
        res.rows.push_back({k, k * c.dt, c.setpoint, y, u, e});

        if (c.mode == SimMode::UntilSettled) {
            hold = (std::fabs(e) <= c.eps) ? hold + 1 : 0;
            if (hold >= c.holdSteps) {
                res.settled = true;
                res.settleStep = k - c.holdSteps + 1;
                break;
            }
        }
        y = plant->calculate(y, u);
    }
    return res;
}

void writeTable(std::ostream& out, const std::vector<SimRow>& rows)
{
    out << std::setw(6) << "k" << std::setw(12) << "t" << std::setw(12) << "w"
        << std::setw(12) << "y" << std::setw(12) << "u" << std::setw(12) << "e" << "\n";
    out << std::fixed << std::setprecision(4);
    for (const auto& r : rows)
        out << std::setw(6) << r.k << std::setw(12) << r.t << std::setw(12) << r.w
            << std::setw(12) << r.y << std::setw(12) << r.u << std::setw(12) << r.e << "\n";
}

void writeCsv(std::ostream& out, const std::vector<SimRow>& rows)
{
    out << "k,t,w,y,u,e\n" << std::setprecision(6);
    for (const auto& r : rows)
        out << r.k << "," << r.t << "," << r.w << "," << r.y << ","
            << r.u << "," << r.e << "\n";
}