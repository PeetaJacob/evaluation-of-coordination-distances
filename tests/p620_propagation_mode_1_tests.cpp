#include "p620_propagation_mode_1.h"

#include <cmath>
#include <memory>
#include <vector>

#include <gtest/gtest.h>

namespace {

using p620::AngleDeg;
using p620::Dimensionless;
using p620::DistanceKm;
using p620::FrequencyGHz;
using p620::LossDb;
using p620::PropagationMode1Input;
using p620::PropagationMode1IterativeSolver;
using p620::PropagationMode1Model;
using p620::PropagationMode1Point;
using p620::Refractivity;
using p620::TimePercentage;
using p620::VectorPropagationMode1Profile;
using p620::WaterVapourDensityGm3;

constexpr double kTolerance = 1.0e-9;
constexpr double kDegreesToRadians = 3.14159265358979323846264338327950288 / 180.0;

double log10_base_10(double value) {
    return std::log10(value);
}

double cosine_from_degrees(double angle_deg) {
    return std::cos(angle_deg * kDegreesToRadians);
}

PropagationMode1Input make_input(
    std::shared_ptr<const VectorPropagationMode1Profile> profile) {
    return PropagationMode1Input{
        .f = FrequencyGHz{6.0},
        .p1 = TimePercentage{0.1},
        .dmin = DistanceKm{10.0},
        .dmax1 = DistanceKm{40.0},
        .Lb_p1 = LossDb{180.0},
        .A_h = LossDb{5.0},
        .theta_h = AngleDeg{1.0},
        .N0 = Refractivity{320.0},
        .beta_p = Dimensionless{0.5},
        .zeta_r = AngleDeg{45.0},
        .d_c = DistanceKm{5.0},
        .rho_0 = WaterVapourDensityGm3{7.0},
        .rho_dmin = WaterVapourDensityGm3{6.0},
        .profile = std::move(profile),
    };
}

std::shared_ptr<const VectorPropagationMode1Profile> make_profile(
    std::vector<PropagationMode1Point> points) {
    return std::make_shared<VectorPropagationMode1Profile>(std::move(points));
}

TEST(P620PropagationMode1Test, PrecomputationMatchesSection3Equations20To30) {
    const auto profile = make_profile(
        {
            PropagationMode1Point{DistanceKm{10.0}, WaterVapourDensityGm3{6.0}, DistanceKm{4.0}, DistanceKm{2.0}},
        });

    const PropagationMode1Input input = make_input(profile);
    const PropagationMode1Model model;
    const auto result = model.precompute(input);

    const double gamma_o_expected =
        (7.19e-3 + (6.09 / (std::pow(input.f.value, 2.0) + 0.227)) +
         (4.81 / (std::pow(input.f.value - 57.0, 2.0) + 1.50))) *
        std::pow(input.f.value, 2.0) * 1.0e-3;
    const double gamma_wt_expected =
        (0.050 + (0.0021 * 3.0) + (3.6 / (std::pow(input.f.value - 22.2, 2.0) + 8.5))) *
        std::pow(input.f.value, 2.0) * 3.0 * 1.0e-4;
    const double rho_mean = (input.rho_0.value + input.rho_dmin.value) / 2.0;
    const double gamma_w_rho_mean =
        (0.050 + (0.0021 * rho_mean) + (3.6 / (std::pow(input.f.value - 22.2, 2.0) + 8.5))) *
        std::pow(input.f.value, 2.0) * rho_mean * 1.0e-4;
    const double A_w_expected = input.dmin.value * gamma_w_rho_mean;
    const double gamma_d_expected = 0.05 * std::cbrt(input.f.value);
    const double A_c_expected = -6.0 / (1.0 + input.d_c.value);
    const double A1_expected =
        122.43 + (16.5 * log10_base_10(input.f.value)) + input.A_h.value + A_c_expected + A_w_expected;
    const double L3_expected = input.Lb_p1.value - A1_expected;
    const double L_f_expected =
        (25.0 * log10_base_10(input.f.value)) -
        (2.5 * std::pow(log10_base_10(input.f.value / 2.0), 2.0));
    const double A2_expected =
        187.36 + (10.0 * input.theta_h.value) + L_f_expected - (0.15 * input.N0.value) -
        (10.1 * std::pow(-log10_base_10(input.p1.value / 50.0), 0.7));
    const double L4_expected = input.Lb_p1.value - A2_expected;

    EXPECT_NEAR(result.gamma_o.value, gamma_o_expected, 1.0e-12);
    EXPECT_NEAR(result.gamma_wt.value, gamma_wt_expected, 1.0e-12);
    EXPECT_NEAR(result.A_w.value, A_w_expected, 1.0e-12);
    EXPECT_NEAR(result.gamma_d.value, gamma_d_expected, 1.0e-12);
    EXPECT_NEAR(result.A_c.value, A_c_expected, 1.0e-12);
    EXPECT_NEAR(result.A1.value, A1_expected, 1.0e-12);
    EXPECT_NEAR(result.L3.value, L3_expected, 1.0e-12);
    EXPECT_NEAR(result.L_f.value, L_f_expected, 1.0e-12);
    EXPECT_NEAR(result.A2.value, A2_expected, 1.0e-12);
    EXPECT_NEAR(result.L4.value, L4_expected, 1.0e-12);
}

TEST(P620PropagationMode1Test, IterationComputesL5AndL6Independently) {
    const auto profile = make_profile(
        {
            PropagationMode1Point{DistanceKm{10.0}, WaterVapourDensityGm3{6.0}, DistanceKm{4.0}, DistanceKm{2.0}},
        });

    const PropagationMode1Input input = make_input(profile);
    const PropagationMode1Model model;
    const auto precomputation = model.precompute(input);

    const double gamma_w_rhoi =
        model.gamma_w(input.f, WaterVapourDensityGm3{6.0}).value;
    const auto iteration =
        model.evaluate_iteration(input, precomputation, 0U, LossDb{gamma_w_rhoi});

    const double Ag_expected =
        (precomputation.gamma_o.value + precomputation.gamma_d.value) * 10.0 + gamma_w_rhoi;
    const double tau_expected = 1.0 - std::exp(-(4.12e-4 * std::pow(4.0, 2.4)));
    const double mu1_expected =
        std::min(std::pow(std::pow(10.0, -2.0 / (16.0 - (6.6 * tau_expected))) +
                              std::pow(10.0, (0.496 + (0.354 * tau_expected)) * 5.0),
                          0.2),
                 1.0);
    const double sigma_expected = std::max(-0.6 - (8.5e-9 * std::pow(10.0, 3.1) * tau_expected), -3.4);
    const double mu2_expected = std::min(std::pow(2.48e-4 * std::pow(10.0, 2.0), sigma_expected), 1.0);
    const double mu4_expected = std::pow(10.0, (-0.935 + (0.0176 * 45.0)) * log10_base_10(mu1_expected));
    const double beta_expected = 0.5 * mu1_expected * mu2_expected * mu4_expected;
    const double log_beta = log10_base_10(beta_expected);
    const double Gamma_expected =
        (1.076 / std::pow(2.0058 - log_beta, 1.012)) *
        std::exp(-((9.51 - (4.8 * log_beta) + (0.198 * std::pow(log_beta, 2.0))) * 1.0e-6 *
                   std::pow(10.0, 1.13)));
    const double p1_over_beta = input.p1.value / beta_expected;
    const double L5_expected =
        Ag_expected + ((1.2 + (3.7e-3 * 10.0)) * log10_base_10(p1_over_beta)) +
        (12.0 * std::pow(p1_over_beta, -Gamma_expected));
    const double L6_expected =
        (20.0 * log10_base_10(10.0)) +
        (5.73e-4 * (112.0 - (15.0 * cosine_from_degrees(90.0))) * 10.0) +
        ((precomputation.gamma_o.value + precomputation.gamma_wt.value) * 10.0);

    EXPECT_NEAR(iteration.Ag.value, Ag_expected, 1.0e-12);
    EXPECT_NEAR(iteration.tau.value, tau_expected, 1.0e-12);
    EXPECT_NEAR(iteration.mu1.value, mu1_expected, 1.0e-12);
    EXPECT_NEAR(iteration.mu2.value, mu2_expected, 1.0e-12);
    EXPECT_NEAR(iteration.mu4.value, mu4_expected, 1.0e-12);
    EXPECT_NEAR(iteration.beta.value, beta_expected, 1.0e-12);
    EXPECT_NEAR(iteration.Gamma.value, Gamma_expected, 1.0e-12);
    EXPECT_NEAR(iteration.L5.value, L5_expected, 1.0e-12);
    EXPECT_NEAR(iteration.L6.value, L6_expected, 1.0e-12);
    EXPECT_NE(iteration.L5.value, iteration.L6.value);
}

TEST(P620PropagationMode1Test, SolverUsesOneKilometreStepAndStopsWhenThresholdsAreMet) {
    const auto profile = make_profile(
        {
            PropagationMode1Point{DistanceKm{10.0}, WaterVapourDensityGm3{6.0}, DistanceKm{4.0}, DistanceKm{2.0}},
            PropagationMode1Point{DistanceKm{11.0}, WaterVapourDensityGm3{6.1}, DistanceKm{4.1}, DistanceKm{2.0}},
            PropagationMode1Point{DistanceKm{12.0}, WaterVapourDensityGm3{6.2}, DistanceKm{4.2}, DistanceKm{2.0}},
        });

    PropagationMode1Input input = make_input(profile);
    input.Lb_p1 = LossDb{150.0};
    input.dmax1 = DistanceKm{20.0};

    const PropagationMode1IterativeSolver solver;
    const auto output = solver.solve(input);

    ASSERT_EQ(output.iterations.size(), 1U);
    EXPECT_NEAR(output.d1.value, 10.0, kTolerance);
    EXPECT_FALSE(output.reached_dmax1);
    EXPECT_GE(output.L5.value, output.L3.value);
    EXPECT_GE(output.L6.value, output.L4.value);
}

TEST(P620PropagationMode1Test, SolverStopsAtDistanceLimitWhenThresholdsRemainUnmet) {
    const auto profile = make_profile(
        {
            PropagationMode1Point{DistanceKm{10.0}, WaterVapourDensityGm3{6.0}, DistanceKm{4.0}, DistanceKm{2.0}},
            PropagationMode1Point{DistanceKm{11.0}, WaterVapourDensityGm3{6.0}, DistanceKm{4.0}, DistanceKm{2.0}},
            PropagationMode1Point{DistanceKm{12.0}, WaterVapourDensityGm3{6.0}, DistanceKm{4.0}, DistanceKm{2.0}},
        });

    PropagationMode1Input input = make_input(profile);
    input.Lb_p1 = LossDb{350.0};
    input.dmax1 = DistanceKm{12.0};

    const PropagationMode1IterativeSolver solver;
    const auto output = solver.solve(input);

    ASSERT_EQ(output.iterations.size(), 3U);
    EXPECT_NEAR(output.iterations[1].di.value - output.iterations[0].di.value, 1.0, kTolerance);
    EXPECT_NEAR(output.iterations[2].di.value - output.iterations[1].di.value, 1.0, kTolerance);
    EXPECT_NEAR(output.d1.value, 12.0, kTolerance);
    EXPECT_TRUE(output.reached_dmax1);
    EXPECT_FALSE(output.iterations.back().ducting_condition_met && output.iterations.back().troposcatter_condition_met);
}

TEST(P620PropagationMode1Test, ExtremeFrequenciesRemainFiniteAtApplicabilityBounds) {
    const auto profile = make_profile(
        {
            PropagationMode1Point{DistanceKm{10.0}, WaterVapourDensityGm3{0.0}, DistanceKm{1.0}, DistanceKm{1.0}},
        });

    PropagationMode1Input lower_input = make_input(profile);
    lower_input.f = FrequencyGHz{0.79};

    PropagationMode1Input upper_input = make_input(profile);
    upper_input.f = FrequencyGHz{60.0};

    const PropagationMode1Model model;
    const auto lower = model.precompute(lower_input);
    const auto upper = model.precompute(upper_input);

    EXPECT_TRUE(std::isfinite(lower.gamma_o.value));
    EXPECT_TRUE(std::isfinite(lower.gamma_wt.value));
    EXPECT_TRUE(std::isfinite(upper.gamma_o.value));
    EXPECT_TRUE(std::isfinite(upper.gamma_wt.value));
    EXPECT_GT(upper.gamma_o.value, 0.0);
}

TEST(P620PropagationMode1Test, ExtremeTimePercentagesRemainFiniteAtApplicabilityBounds) {
    const auto profile = make_profile(
        {
            PropagationMode1Point{DistanceKm{10.0}, WaterVapourDensityGm3{4.0}, DistanceKm{2.0}, DistanceKm{2.0}},
        });

    PropagationMode1Input minimum_input = make_input(profile);
    minimum_input.p1 = TimePercentage{0.001};

    PropagationMode1Input maximum_input = make_input(profile);
    maximum_input.p1 = TimePercentage{50.0};

    const PropagationMode1Model model;
    const auto minimum = model.precompute(minimum_input);
    const auto maximum = model.precompute(maximum_input);

    EXPECT_TRUE(std::isfinite(minimum.A2.value));
    EXPECT_TRUE(std::isfinite(minimum.L4.value));
    EXPECT_TRUE(std::isfinite(maximum.A2.value));
    EXPECT_TRUE(std::isfinite(maximum.L4.value));
}

TEST(P620PropagationMode1Test, DistanceOutputsRemainInKilometresAndMonotonic) {
    const auto profile = make_profile(
        {
            PropagationMode1Point{DistanceKm{10.0}, WaterVapourDensityGm3{5.0}, DistanceKm{3.0}, DistanceKm{2.0}},
            PropagationMode1Point{DistanceKm{11.0}, WaterVapourDensityGm3{5.0}, DistanceKm{3.0}, DistanceKm{2.0}},
            PropagationMode1Point{DistanceKm{12.0}, WaterVapourDensityGm3{5.0}, DistanceKm{3.0}, DistanceKm{2.0}},
        });

    PropagationMode1Input input = make_input(profile);
    input.Lb_p1 = LossDb{320.0};
    input.dmax1 = DistanceKm{12.0};

    const PropagationMode1IterativeSolver solver;
    const auto output = solver.solve(input);

    ASSERT_EQ(output.iterations.size(), 3U);
    EXPECT_NEAR(output.iterations[0].di.value, 10.0, kTolerance);
    EXPECT_NEAR(output.iterations[1].di.value, 11.0, kTolerance);
    EXPECT_NEAR(output.iterations[2].di.value, 12.0, kTolerance);
    EXPECT_LE(output.iterations.front().di.value, output.iterations.back().di.value);
}

}  // namespace
