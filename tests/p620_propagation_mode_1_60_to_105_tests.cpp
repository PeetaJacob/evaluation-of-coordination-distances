#include "p620_propagation_mode_1_60_to_105.h"

#include <cmath>

#include <gtest/gtest.h>

namespace {

using p620::DistanceKm;
using p620::FrequencyGHz;
using p620::LossDb;
using p620::PropagationMode1_60To105AbsorptionCalculator;
using p620::PropagationMode1_60To105ContourType;
using p620::PropagationMode1_60To105Input;
using p620::PropagationMode1_60To105IterativeSolver;
using p620::PropagationMode1_60To105Model;
using p620::TimePercentage;

constexpr double kTolerance = 1.0e-9;

double log10_base_10(double value) {
    return std::log10(value);
}

PropagationMode1_60To105Input make_input() {
    return PropagationMode1_60To105Input{
        .f = FrequencyGHz{60.0},
        .p = TimePercentage{0.1},
        .dmin = DistanceKm{10.0},
        .dmax1 = DistanceKm{20.0},
        .s = DistanceKm{1.0},
        .A_h = LossDb{5.0},
        .Lb_p = LossDb{158.8},
        .Lbq_p = LossDb{163.2},
        .contour_type = PropagationMode1_60To105ContourType::MainOrSupplementary,
        .d1 = DistanceKm{12.0},
    };
}

TEST(P620PropagationMode1_60To105Test, AbsorptionMatchesEquations43To45) {
    const PropagationMode1_60To105AbsorptionCalculator calculator;

    const auto low_branch = calculator.calculate(FrequencyGHz{60.0});
    const auto high_branch = calculator.calculate(FrequencyGHz{80.0});

    const double gamma_om_low_expected =
        ((2.0e-4 * (1.0 - 1.2e-5 * std::pow(60.0, 1.5))) +
         (4.0 / (std::pow(60.0 - 63.0, 2.0) + 0.936)) +
         (0.28 / (std::pow(60.0 - 118.75, 2.0) + 1.771))) *
        std::pow(60.0, 2.0) * 6.24e-4;
    const double gamma_wm_low_expected =
        (0.039 + 7.7e-4 * std::pow(60.0, 0.5)) * std::pow(60.0, 2.0) * 2.369e-4;
    const double gamma_gm_low_expected = gamma_om_low_expected + gamma_wm_low_expected;

    const double gamma_wm_high_expected =
        (0.039 + 7.7e-4 * std::pow(80.0, 0.5)) * std::pow(80.0, 2.0) * 2.369e-4;

    EXPECT_NEAR(low_branch.gamma_om.value, gamma_om_low_expected, kTolerance);
    EXPECT_NEAR(low_branch.gamma_wm.value, gamma_wm_low_expected, kTolerance);
    EXPECT_NEAR(low_branch.gamma_gm.value, gamma_gm_low_expected, kTolerance);
    EXPECT_NEAR(high_branch.gamma_om.value, 10.0, kTolerance);
    EXPECT_NEAR(high_branch.gamma_wm.value, gamma_wm_high_expected, kTolerance);
    EXPECT_NEAR(high_branch.gamma_gm.value, 10.0 + gamma_wm_high_expected, kTolerance);
}

TEST(P620PropagationMode1_60To105Test, PrecomputationMatchesEquations46And47) {
    const PropagationMode1_60To105Input input = make_input();
    const PropagationMode1_60To105Model model;

    const auto precomputation = model.precompute(input);

    const double L7_expected = 92.5 + 20.0 * log10_base_10(input.f.value) + input.A_h.value;
    const double L8_expected = input.Lb_p.value - L7_expected;
    const double L8q_expected = input.Lbq_p.value - L7_expected;

    EXPECT_NEAR(precomputation.L7.value, L7_expected, kTolerance);
    EXPECT_NEAR(precomputation.L8.value, L8_expected, kTolerance);
    EXPECT_NEAR(precomputation.L8q.value, L8q_expected, kTolerance);
}

TEST(P620PropagationMode1_60To105Test, IterationMatchesEquations48And49) {
    const PropagationMode1_60To105Input input = make_input();
    const PropagationMode1_60To105Model model;

    const auto precomputation = model.precompute(input);
    const auto iteration = model.evaluate_iteration(input, precomputation, 2U);

    const double di_expected = input.dmin.value + 2.0 * input.s.value;
    const double L9_expected =
        precomputation.absorption.gamma_gm.value * di_expected +
        20.0 * log10_base_10(di_expected) +
        2.6 * (1.0 - std::exp(-di_expected / 10.0)) * log10_base_10(input.p.value / 50.0);

    EXPECT_NEAR(iteration.di.value, di_expected, kTolerance);
    EXPECT_NEAR(iteration.L9.value, L9_expected, kTolerance);
}

TEST(P620PropagationMode1_60To105Test, MainContourSolverUsesOneKilometreStepAndStopsAtThreshold) {
    const PropagationMode1_60To105Input input = make_input();
    const PropagationMode1_60To105IterativeSolver solver;

    const auto output = solver.solve(input);

    ASSERT_EQ(output.iterations.size(), 2U);
    EXPECT_NEAR(output.iterations[1].di.value - output.iterations[0].di.value, 1.0, kTolerance);
    EXPECT_NEAR(output.d1.value, 11.0, kTolerance);
    EXPECT_TRUE(output.iterations.back().threshold_met);
    EXPECT_FALSE(output.reached_distance_limit);
}

TEST(P620PropagationMode1_60To105Test, AuxiliaryContourStopsAtD1LimitWhenThresholdIsNotMet) {
    PropagationMode1_60To105Input input = make_input();
    input.contour_type = PropagationMode1_60To105ContourType::Auxiliary;
    input.Lbq_p = LossDb{164.5};
    input.d1 = DistanceKm{12.0};

    const PropagationMode1_60To105IterativeSolver solver;
    const auto output = solver.solve(input);

    EXPECT_NEAR(output.dq.value, 12.0, kTolerance);
    EXPECT_NEAR(output.d1.value, 12.0, kTolerance);
    EXPECT_TRUE(output.reached_distance_limit);
    EXPECT_FALSE(output.iterations.back().threshold_met);
}

TEST(P620PropagationMode1_60To105Test, ExtremeFrequenciesRemainFiniteAtApplicabilityBounds) {
    const PropagationMode1_60To105AbsorptionCalculator calculator;

    const auto lower = calculator.calculate(FrequencyGHz{60.0});
    const auto upper = calculator.calculate(FrequencyGHz{105.0});

    EXPECT_TRUE(std::isfinite(lower.gamma_gm.value));
    EXPECT_TRUE(std::isfinite(upper.gamma_gm.value));
    EXPECT_GT(lower.gamma_gm.value, 0.0);
    EXPECT_GT(upper.gamma_gm.value, 0.0);
}

TEST(P620PropagationMode1_60To105Test, ExtremeTimePercentagesRemainFiniteAtApplicabilityBounds) {
    PropagationMode1_60To105Input minimum_input = make_input();
    minimum_input.p = TimePercentage{0.001};

    PropagationMode1_60To105Input maximum_input = make_input();
    maximum_input.p = TimePercentage{50.0};

    const PropagationMode1_60To105Model model;
    const auto minimum = model.evaluate_iteration(minimum_input, model.precompute(minimum_input), 0U);
    const auto maximum = model.evaluate_iteration(maximum_input, model.precompute(maximum_input), 0U);

    EXPECT_TRUE(std::isfinite(minimum.L9.value));
    EXPECT_TRUE(std::isfinite(maximum.L9.value));
}

TEST(P620PropagationMode1_60To105Test, DistanceOutputsRemainInKilometres) {
    PropagationMode1_60To105Input input = make_input();
    input.Lb_p = LossDb{500.0};
    input.dmax1 = DistanceKm{12.0};

    const PropagationMode1_60To105IterativeSolver solver;
    const auto output = solver.solve(input);

    ASSERT_EQ(output.iterations.size(), 3U);
    EXPECT_NEAR(output.iterations[0].di.value, 10.0, kTolerance);
    EXPECT_NEAR(output.iterations[1].di.value, 11.0, kTolerance);
    EXPECT_NEAR(output.iterations[2].di.value, 12.0, kTolerance);
    EXPECT_TRUE(output.reached_distance_limit);
}

}  // namespace
