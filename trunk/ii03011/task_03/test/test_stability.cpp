#include <gtest/gtest.h>
#include <sstream>
#include "StabilityAnalyzer.h"

class StableA : public ::testing::TestWithParam<double> {};

TEST_P(StableA, IsStable)
{
    EXPECT_TRUE(stability::isPoleStable(stability::poleOfModel11(GetParam())));
    EXPECT_TRUE(stability::isPoleStable(stability::poleOfModel25(GetParam())));
}

INSTANTIATE_TEST_SUITE_P(Values, StableA, ::testing::Values(0.0, 0.5, -0.5, 0.99));

class UnstableA : public ::testing::TestWithParam<double> {};

TEST_P(UnstableA, IsNotStable)
{
    EXPECT_FALSE(stability::isPoleStable(stability::poleOfModel11(GetParam())));
    EXPECT_FALSE(stability::isPoleStable(stability::poleOfModel25(GetParam())));
}

INSTANTIATE_TEST_SUITE_P(Values, UnstableA, ::testing::Values(1.01, 1.5, -2.0, 10.0));

TEST(Stability, BoundaryIsNotStable)
{
    EXPECT_FALSE(stability::isPoleStable(1.0));
    EXPECT_FALSE(stability::isPoleStable(-1.0));
}

TEST(Stability, IntegratorModel39PoleIsOne)
{
    EXPECT_DOUBLE_EQ(1.0, stability::poleOfModel39());
    EXPECT_FALSE(stability::isPoleStable(stability::poleOfModel39()));
}

TEST(Warning, UnstablePrintsWarning)
{
    std::ostringstream out;
    EXPECT_TRUE(stability::reportInstability("1.1", stability::poleOfModel11(1.5), out));
    EXPECT_NE(std::string::npos, out.str().find("WARNING"));
    EXPECT_NE(std::string::npos, out.str().find("1.1"));
}

TEST(Warning, StablePrintsNothing)
{
    std::ostringstream out;
    EXPECT_FALSE(stability::reportInstability("1.1", stability::poleOfModel11(0.5), out));
    EXPECT_TRUE(out.str().empty());
}

TEST(Warning, Model39AlwaysWarns)
{
    std::ostringstream out;
    EXPECT_TRUE(stability::reportInstability("3.9", stability::poleOfModel39(), out));
}
