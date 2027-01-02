#include "Input.h"
#include <cmath>

namespace signals {

double sample(Kind kind, double t, double amplitude)
{
    switch (kind) {
    case Kind::Step:
        return amplitude;
    case Kind::Impulse:
        return (t <= 0.0) ? amplitude : 0.0;
    case Kind::Harmonic:
        return amplitude * std::sin(t);
    }
    return 0.0;
}

const char* nameOf(Kind kind)
{
    switch (kind) {
    case Kind::Step:
        return "step";
    case Kind::Impulse:
        return "impulse";
    case Kind::Harmonic:
        return "harmonic";
    }
    return "unknown";
}

}  // namespace signals
