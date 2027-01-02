#include <gtest/gtest.h>
#include <stdexcept>
#include "PidController.h"

TEST(Pid, CoefficientsMatchFormula)
{
    PidController p(2.0, 0.5, 4.0, 0.5, -100, 100);   // dt = 0.5
    EXPECT_NEAR(2.0 + 0.5 * 0.5 + 4.0 / 0.5, p.q0(), 1e-12);
    EXPECT_NEAR(-2.0 - 2 * 4.0 / 0.5, p.q1(), 1e-12);
    EXPECT_NEAR(4.0 / 0.5, p.q2(), 1e-12);
}

TEST(Pid, FirstStepProportionalOnly)
{
    PidController p(2.0, 0.0, 0.0, 1.0, -100, 100);
    EXPECT_NEAR(6.0, p.update(3.0), 1e-12);            // Kp * e
}

TEST(Pid, ProportionalActsAsPositionalForm)
{
    PidController p(2.0, 0.0, 0.0, 1.0, -100, 100);
    p.update(3.0);
    EXPECT_NEAR(2.0, p.update(1.0), 1e-12);            // Kp * e(k), а не накопление
}

TEST(Pid, IntegralAccumulates)
{
    PidController p(0.0, 1.0, 0.0, 0.5, -100, 100);
    EXPECT_NEAR(0.5, p.update(1.0), 1e-12);
    EXPECT_NEAR(1.0, p.update(1.0), 1e-12);
}

TEST(Pid, DerivativeReactsToChange)
{
    PidController p(0.0, 0.0, 1.0, 1.0, -100, 100);
    EXPECT_NEAR(1.0, p.update(1.0), 1e-12);            // скачок: 1*(1-0)
    EXPECT_NEAR(0.0, p.update(1.0), 1e-12);            // ошибка постоянна
}

TEST(Pid, OutputIsClamped)
{
    PidController p(10.0, 0.0, 0.0, 1.0, -1.0, 1.0);
    EXPECT_NEAR(1.0, p.update(5.0), 1e-12);
    EXPECT_NEAR(-1.0, p.update(-5.0), 1e-12);
}

TEST(Pid, AntiWindupRecoversQuickly)
{
    PidController p(0.0, 1.0, 0.0, 1.0, 0.0, 1.0);
    for (int i = 0; i < 100; i++) p.update(1.0);       // долго в насыщении
    EXPECT_NEAR(1.0, p.output(), 1e-12);
    // ошибка сменила знак: выход сразу уходит с границы, а не "разматывает" сумму
    EXPECT_LT(p.update(-0.5), 1.0);
}

TEST(Pid, ResetClearsState)
{
    PidController p(1.0, 1.0, 1.0, 1.0, -100, 100);
    p.update(3.0);
    p.reset();
    EXPECT_EQ(0.0, p.output());
    PidController fresh(1.0, 1.0, 1.0, 1.0, -100, 100);
    EXPECT_NEAR(fresh.update(2.0), p.update(2.0), 1e-12);
}

TEST(Pid, InvalidArgumentsThrow)
{
    EXPECT_THROW(PidController(1, 0, 0, 0.0, -1, 1), std::invalid_argument);
    EXPECT_THROW(PidController(1, 0, 0, 1.0, 1, 1), std::invalid_argument);
}