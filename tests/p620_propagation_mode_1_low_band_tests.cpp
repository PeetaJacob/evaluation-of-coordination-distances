#include "p620_propagation_mode_1_low_band.h"

#include <cmath>
#include <memory>
#include <vector>

#include <gtest/gtest.h>

namespace {

using p620::DistanceKm;
using p620::FrequencyGHz;
using p620::LossDb;
using p620::PropagationMode1LowBandInput;
using p620::PropagationMode1LowBandIterativeSolver;
using p620::PropagationMode1LowBandModel;
using p620::PropagationMode1LowBandPathClassification;
using p620::PropagationMode1LowBandPathSegment;
using p620::SegmentedPropagationMode1LowBandPathProfile;
using p620::TimePercentage;

constexpr double kTolerance = 1.0e-9;

double log10_base_10(double value) {
    return std::log10(value);
}

PropagationMode1LowBandInput make_input(
    std::shared_ptr<const SegmentedPropagationMode1LowBandPathProfile> profile) {
    return PropagationMode1LowBandInput{
        .f = FrequencyGHz{0.4},
        .p1 = TimePercentage{10.0},
        .dmin = DistanceKm{10.0},
        .dmax1 = DistanceKm{30.0},
        .s = DistanceKm{1.0},
        .Lb_p1 = LossDb{161.0},
        .A_h = LossDb{15.0},
        .profile = std::move(profile),
    };
}

std::shared_ptr<const SegmentedPropagationMode1LowBandPathProfile> make_profile(
    std::vector<PropagationMode1LowBandPathSegment> segments) {
    return std::make_shared<SegmentedPropagationMode1LowBandPathProfile>(std::move(segments));
}

TEST(P620PropagationMode1LowBandTest, L1AndInlandLossMatchEquations14To16) {
    const auto profile = make_profile(
        {
            {PropagationMode1LowBandPathClassification::Inland, DistanceKm{50.0}},
        });
    const PropagationMode1LowBandInput input = make_input(profile);
    const PropagationMode1LowBandModel model;

    const LossDb L1 = model.evaluate_L1(input);
    const auto iteration = model.evaluate_iteration(input, 0U);

    const double expected_L1 = input.Lb_p1.value - input.A_h.value;
    const double expected_Lbl =
        142.8 + 20.0 * log10_base_10(input.f.value) + 10.0 * log10_base_10(input.p1.value) +
        0.1 * input.dmin.value;

    EXPECT_NEAR(L1.value, expected_L1, kTolerance);
    EXPECT_NEAR(iteration.Lbl.value, expected_Lbl, kTolerance);
    EXPECT_NEAR(iteration.L2.value, expected_Lbl, kTolerance);
    EXPECT_TRUE(iteration.all_inland);
}

TEST(P620PropagationMode1LowBandTest, ColdAndWarmSeaLossesAreDistinctAndExplicit) {
    const PropagationMode1LowBandModel model;

    const auto cold_profile = make_profile(
        {
            {PropagationMode1LowBandPathClassification::ColdSea, DistanceKm{50.0}},
        });
    const auto warm_profile = make_profile(
        {
            {PropagationMode1LowBandPathClassification::WarmSea, DistanceKm{50.0}},
        });

    const PropagationMode1LowBandInput cold_input = make_input(cold_profile);
    const PropagationMode1LowBandInput warm_input = make_input(warm_profile);

    const auto cold_iteration = model.evaluate_iteration(cold_input, 0U);
    const auto warm_iteration = model.evaluate_iteration(warm_input, 0U);

    const double di = cold_input.dmin.value;
    const double expected_Lbs_cold =
        49.91 * log10_base_10(di + 1840.0 * std::pow(cold_input.f.value, 1.76)) +
        1.195 * std::pow(cold_input.f.value, 0.393) *
            std::pow(log10_base_10(cold_input.p1.value), 1.38) * std::pow(di, 0.597) +
        ((0.01 * di) - 70.0) * (cold_input.f.value - 0.1581) +
        (0.02 - (2.0e-5 * std::pow(cold_input.p1.value, 2.0))) * di +
        9.72e-9 * std::pow(di, 2.0) * std::pow(cold_input.p1.value, 2.0) + 20.2;
    const double expected_Lbs_warm =
        49.343 * log10_base_10(di + 1840.0 * std::pow(warm_input.f.value, 1.58)) +
        1.266 *
            std::pow(
                log10_base_10(warm_input.p1.value),
                0.468 + (2.598 * warm_input.f.value)) *
            std::pow(di, 0.453) +
        ((0.037 * di) - 70.0) * (warm_input.f.value - 0.1581) +
        1.95e-10 * std::pow(di, 2.0) * std::pow(warm_input.p1.value, 3.0) + 20.2;

    EXPECT_NEAR(cold_iteration.Lbs.value, expected_Lbs_cold, kTolerance);
    EXPECT_NEAR(warm_iteration.Lbs.value, expected_Lbs_warm, kTolerance);
    EXPECT_EQ(
        cold_iteration.effective_sea_classification,
        PropagationMode1LowBandPathClassification::ColdSea);
    EXPECT_EQ(
        warm_iteration.effective_sea_classification,
        PropagationMode1LowBandPathClassification::WarmSea);
    EXPECT_GT(std::abs(cold_iteration.Lbs.value - warm_iteration.Lbs.value), 1.0e-6);
}

TEST(P620PropagationMode1LowBandTest, LandSeaInterpolationMatchesEquation18) {
    const auto profile = make_profile(
        {
            {PropagationMode1LowBandPathClassification::Inland, DistanceKm{12.0}},
            {PropagationMode1LowBandPathClassification::ColdSea, DistanceKm{5.0}},
            {PropagationMode1LowBandPathClassification::WarmSea, DistanceKm{20.0}},
        });
    const PropagationMode1LowBandInput input = make_input(profile);
    const PropagationMode1LowBandModel model;

    const auto iteration = model.evaluate_iteration(input, 10U);

    const double di = input.dmin.value + 10.0 * input.s.value;
    const double d_tm = 12.0;
    const double Lbl =
        142.8 + 20.0 * log10_base_10(input.f.value) + 10.0 * log10_base_10(input.p1.value) +
        0.1 * di;
    const double Lbs_warm =
        49.343 * log10_base_10(di + 1840.0 * std::pow(input.f.value, 1.58)) +
        1.266 * std::pow(log10_base_10(input.p1.value), 0.468 + (2.598 * input.f.value)) *
            std::pow(di, 0.453) +
        ((0.037 * di) - 70.0) * (input.f.value - 0.1581) +
        1.95e-10 * std::pow(di, 2.0) * std::pow(input.p1.value, 3.0) + 20.2;
    const double expected_L2 =
        Lbs_warm + (1.0 - std::exp(-5.5 * std::pow(d_tm / di, 1.1))) * (Lbl - Lbs_warm);

    EXPECT_TRUE(iteration.mixed_land_sea);
    EXPECT_EQ(
        iteration.effective_sea_classification,
        PropagationMode1LowBandPathClassification::WarmSea);
    EXPECT_NEAR(iteration.L2.value, expected_L2, kTolerance);
}

TEST(P620PropagationMode1LowBandTest, SolverUsesInputStepAndStopsAtThreshold) {
    const auto profile = make_profile(
        {
            {PropagationMode1LowBandPathClassification::Inland, DistanceKm{50.0}},
        });
    const PropagationMode1LowBandInput input = make_input(profile);
    const PropagationMode1LowBandIterativeSolver solver;

    const auto output = solver.solve(input);

    ASSERT_EQ(output.iterations.size(), 3U);
    EXPECT_NEAR(output.d1.value, 12.0, kTolerance);
    EXPECT_NEAR(output.iterations[1].di.value - output.iterations[0].di.value, 1.0, kTolerance);
    EXPECT_TRUE(output.iterations.back().threshold_met);
    EXPECT_FALSE(output.reached_dmax1);
}

TEST(P620PropagationMode1LowBandTest, SolverStopsAtDistanceLimitWhenThresholdRemainsUnmet) {
    const auto profile = make_profile(
        {
            {PropagationMode1LowBandPathClassification::Inland, DistanceKm{50.0}},
        });
    PropagationMode1LowBandInput input = make_input(profile);
    input.Lb_p1 = LossDb{250.0};
    input.dmax1 = DistanceKm{12.0};

    const PropagationMode1LowBandIterativeSolver solver;
    const auto output = solver.solve(input);

    ASSERT_EQ(output.iterations.size(), 3U);
    EXPECT_NEAR(output.d1.value, 12.0, kTolerance);
    EXPECT_TRUE(output.reached_dmax1);
    EXPECT_FALSE(output.iterations.back().threshold_met);
}

TEST(P620PropagationMode1LowBandTest, ExtremeFrequenciesRemainFiniteAtApplicabilityBounds) {
    const auto profile = make_profile(
        {
            {PropagationMode1LowBandPathClassification::WarmSea, DistanceKm{50.0}},
        });

    PropagationMode1LowBandInput low_input = make_input(profile);
    low_input.f = FrequencyGHz{0.1};

    PropagationMode1LowBandInput high_input = make_input(profile);
    high_input.f = FrequencyGHz{0.79};

    const PropagationMode1LowBandModel model;
    const auto low_iteration = model.evaluate_iteration(low_input, 0U);
    const auto high_iteration = model.evaluate_iteration(high_input, 0U);

    EXPECT_TRUE(std::isfinite(low_iteration.Lbs.value));
    EXPECT_TRUE(std::isfinite(high_iteration.Lbs.value));
}

TEST(P620PropagationMode1LowBandTest, ExtremeTimePercentagesRemainFiniteAtApplicabilityBounds) {
    const auto profile = make_profile(
        {
            {PropagationMode1LowBandPathClassification::ColdSea, DistanceKm{50.0}},
        });

    PropagationMode1LowBandInput minimum_input = make_input(profile);
    minimum_input.p1 = TimePercentage{1.0};

    PropagationMode1LowBandInput maximum_input = make_input(profile);
    maximum_input.p1 = TimePercentage{50.0};

    const PropagationMode1LowBandModel model;
    const auto minimum = model.evaluate_iteration(minimum_input, 0U);
    const auto maximum = model.evaluate_iteration(maximum_input, 0U);

    EXPECT_TRUE(std::isfinite(minimum.L2.value));
    EXPECT_TRUE(std::isfinite(maximum.L2.value));
}

}  // namespace
