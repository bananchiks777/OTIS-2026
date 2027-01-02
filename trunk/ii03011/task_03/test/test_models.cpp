#include <gtest/gtest.h>
#include <cmath>
#include "Input.h"
#include "Model.h"

TEST(Input, StepIsConstant)
{
    EXPECT_DOUBLE_EQ(1.0, signals::sample(signals::Kind::Step, 0.0));
    EXPECT_DOUBLE_EQ(2.5, signals::sample(signals::Kind::Step, 5.0, 2.5));
}

TEST(Input, ImpulseOnlyAtStart)
{
    EXPECT_DOUBLE_EQ(1.0, signals::sample(signals::Kind::Impulse, 0.0));
    EXPECT_DOUBLE_EQ(0.0, signals::sample(signals::Kind::Impulse, 0.5));
    EXPECT_DOUBLE_EQ(0.0, signals::sample(signals::Kind::Impulse, 3.0));
}

TEST(Input, HarmonicIsSine)
{
    EXPECT_NEAR(0.0, signals::sample(signals::Kind::Harmonic, 0.0), 1e-9);
    EXPECT_NEAR(1.0, signals::sample(signals::Kind::Harmonic, 3.14159265358979 / 2), 1e-9);
}

TEST(Model11, HandComputed)
{
    Model11 m(0.5, 2.0);
    EXPECT_NEAR(2.5, m.calculate(1, 1), 1e-9);
    EXPECT_NEAR(1.0, m.calculate(2, 0), 1e-9);
}

TEST(Model25, HandComputed)
{
    Model25 m(0.5, 2.0);
    EXPECT_NEAR(1.2642411, m.calculate(0, 1), 1e-6);
    EXPECT_NEAR(-1.2642411, m.calculate(0, -1), 1e-6);
    EXPECT_NEAR(1.7642411, m.calculate(1, 1), 1e-6);
}

TEST(Model39, HandComputed)
{
    Model39 m(2.0, 0.1);
    EXPECT_NEAR(0.1523188, m.calculate(0, 1), 1e-6);
    EXPECT_NEAR(1.0, m.calculate(1, 0), 1e-9);
}

TEST(Model25, ZeroInput)
{
    Model25 m(0.5, 2.0);
    EXPECT_NEAR(1.5, m.calculate(3, 0), 1e-9);
}

TEST(Model25, Saturation)
{
    Model25 m(0.5, 2.0);
    EXPECT_NEAR(2.0, m.calculate(0, 50), 1e-9);
    EXPECT_NEAR(-2.0, m.calculate(0, -50), 1e-9);
}

TEST(Model39, Saturation)
{
    Model39 m(2.0, 0.1);
    EXPECT_NEAR(0.2, m.calculate(0, 20), 1e-9);
    EXPECT_NEAR(-0.2, m.calculate(0, -20), 1e-9);
}

TEST(Rest, ZeroInputZeroStateStaysZero)
{
    Model11 m1(0.5, 2.0);
    Model25 m2(0.5, 2.0);
    Model39 m3(2.0, 0.1);
    EXPECT_DOUBLE_EQ(0.0, m1.calculate(0, 0));
    EXPECT_DOUBLE_EQ(0.0, m2.calculate(0, 0));
    EXPECT_DOUBLE_EQ(0.0, m3.calculate(0, 0));
}

class Model11Step : public ::testing::TestWithParam<double> {};

TEST_P(Model11Step, MatchesFormula)
{
    double a = GetParam();
    double b = 2.0;
    Model11 m(a, b);

    double y = 0;
    for (int n = 1; n <= 10; n++) {
        y = m.calculate(y, signals::sample(signals::Kind::Step, 0.0));
        double expected = b * (1 - std::pow(a, n)) / (1 - a);
        EXPECT_NEAR(expected, y, 1e-9) << "n = " << n;
    }
}

INSTANTIATE_TEST_SUITE_P(Coefficients, Model11Step,
                         ::testing::Values(0.5, -0.5, 0.9, 0.0));

class Model11Convergence : public ::testing::TestWithParam<double> {};

TEST_P(Model11Convergence, GoesToFixedPoint)
{
    double a = GetParam();
    double b = 2.0;
    Model11 m(a, b);

    double y = 0;
    for (int n = 0; n < 400; n++)
        y = m.calculate(y, signals::sample(signals::Kind::Step, 0.0));

    EXPECT_NEAR(b / (1 - a), y, 1e-6);
}

INSTANTIATE_TEST_SUITE_P(StableA, Model11Convergence,
                         ::testing::Values(0.5, -0.5, 0.9));

class InputModes : public ::testing::TestWithParam<signals::Kind> {};

TEST_P(InputModes, OutputFollowsInput)
{
    signals::Kind kind = GetParam();
    Model11 m(0.0, 2.0);
    double h = 0.5;

    double y = 0;
    for (int k = 0; k < 10; k++) {
        double u = signals::sample(kind, k * h);
        y = m.calculate(y, u);
        EXPECT_NEAR(2.0 * u, y, 1e-9) << "k = " << k;
    }
}

INSTANTIATE_TEST_SUITE_P(Signals, InputModes,
                         ::testing::Values(signals::Kind::Step,
                                           signals::Kind::Impulse,
                                           signals::Kind::Harmonic));

class EulerStep : public ::testing::TestWithParam<double> {};

TEST_P(EulerStep, MatchesAnalytic)
{
    double h = GetParam();
    double b = 2.0;
    Model39 m(b, h);

    double y = 0;
    int n = 10;
    for (int i = 0; i < n; i++)
        y = m.calculate(y, signals::sample(signals::Kind::Step, 0.0));

    double exact = b * std::tanh(1.0) * (n * h);
    EXPECT_NEAR(exact, y, 1e-9);
}

INSTANTIATE_TEST_SUITE_P(Steps, EulerStep, ::testing::Values(0.5, 0.1, 0.01));

TEST(Model11, UnstableDiverges)
{
    Model11 m(2.0, 1.0);
    double y = 0;
    for (int i = 0; i < 30; i++)
        y = m.calculate(y, signals::sample(signals::Kind::Step, 0.0));
    EXPECT_GT(y, 1e8);
}
