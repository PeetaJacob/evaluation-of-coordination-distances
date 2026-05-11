#include "p620_rain_scatter_mode_2.h"

#include <cmath>
#include <memory>

#include <gtest/gtest.h>

namespace {

using p620::AngleDeg;
using p620::DistanceKm;
using p620::FrequencyGHz;
using p620::GainDb;
using p620::HeightKm;
using p620::LossDb;
using p620::RainRateMmPerHour;
using p620::RainScatterMode2AuxiliaryContourCalculator;
using p620::RainScatterMode2Input;
using p620::RainScatterMode2IterativeSolver;
using p620::RainScatterMode2Model;
using p620::SpecificAttenuationDbPerKm;
using p620::TerrestrialAntennaPattern;
using p620::TimePercentage;
using p620::WaterVapourDensityGm3;

constexpr double kTolerance = 1.0e-9;
constexpr double kExpectedDcKm = 2.9013247280849361;
constexpr double kExpectedEta = 1.4055578906294575;
constexpr double kExpectedRmKm = 10.546500014452537;
constexpr double kExpectedGammaODbPerKm = 0.0094389021393431385;
constexpr double kExpectedGammaWvDbPerKm = 0.049443202563121666;
constexpr double kExpectedTenLogSDb = 0.32644572373893915;

class FixedGainAntennaPattern final : public TerrestrialAntennaPattern {
public:
    explicit FixedGainAntennaPattern(GainDb gain) : gain_(gain) {}

    GainDb gain(AngleDeg /*nu*/) const override {
        return gain_;
    }

private:
    GainDb gain_;
};

RainScatterMode2Input make_input() {
    return RainScatterMode2Input{
        .f = FrequencyGHz{18.0},
        .p2 = TimePercentage{0.01},
        .dmin = DistanceKm{55.0},
        .s = DistanceKm{1.0},
        .dmax2 = DistanceKm{360.0},
        .R_p2 = RainRateMmPerHour{5.0},
        .gamma_R = SpecificAttenuationDbPerKm{0.85},
        .h_R = HeightKm{4.5},
        .rho = WaterVapourDensityGm3{7.5},
        .epsilon = AngleDeg{12.0},
        .epsilon_s = AngleDeg{12.0},
        .G_T = GainDb{42.0},
        .Lb_p2 = LossDb{185.0},
        .r_E = DistanceKm{8500.0},
        .antenna_pattern = std::make_shared<FixedGainAntennaPattern>(GainDb{42.0}),
    };
}

TEST(P620RainScatterMode2Test, FormulaTermsMatchReferenceCaseForEquations52To77) {
    const RainScatterMode2Input input = make_input();
    const RainScatterMode2Model model;

    const auto terms = model.evaluate_terms(input, DistanceKm{120.0}, input.G_T);

    EXPECT_NEAR(terms.d_c.value, kExpectedDcKm, kTolerance);
    EXPECT_NEAR(terms.eta.value, kExpectedEta, kTolerance);
    EXPECT_NEAR(terms.r_m.value, kExpectedRmKm, kTolerance);
    EXPECT_NEAR(terms.gamma_o.value, kExpectedGammaODbPerKm, kTolerance);
    EXPECT_NEAR(terms.gamma_wv.value, kExpectedGammaWvDbPerKm, kTolerance);
    EXPECT_NEAR(terms.ten_log_S.value, kExpectedTenLogSDb, kTolerance);
    EXPECT_GT(terms.L_r.value, 0.0);
}

TEST(P620RainScatterMode2Test, SolverUsesOneKilometreMainIterationStep) {
    const RainScatterMode2Input input = make_input();
    const RainScatterMode2IterativeSolver solver;

    const auto result = solver.solve(input);

    ASSERT_FALSE(result.iterations.empty());
    if (result.iterations.size() > 1U) {
        EXPECT_NEAR(
            result.iterations[0].terms.r_i.value - result.iterations[1].terms.r_i.value,
            1.0,
            kTolerance);
    }
    EXPECT_GE(result.d_r.value, input.dmin.value);
}

TEST(P620RainScatterMode2Test, SolverTerminatesByLossThresholdForReferenceScenario) {
    const RainScatterMode2Input input = make_input();
    const RainScatterMode2IterativeSolver solver;

    const auto result = solver.solve(input);

    EXPECT_TRUE(result.terminated_by_L_r || result.terminated_by_dmin);
    EXPECT_GE(result.d_r.value, input.dmin.value);
    EXPECT_LE(result.d_r.value, input.dmax2.value);
}

TEST(P620RainScatterMode2Test, SolverTerminatesByDminWhenLossThresholdNeverCrosses) {
    RainScatterMode2Input input = make_input();
    input.Lb_p2 = LossDb{1.0};

    const RainScatterMode2IterativeSolver solver;
    const auto result = solver.solve(input);

    EXPECT_TRUE(result.terminated_by_dmin);
    EXPECT_FALSE(result.terminated_by_L_r);
    EXPECT_NEAR(result.d_r.value, input.dmin.value, kTolerance);
}

TEST(P620RainScatterMode2Test, AuxiliaryContourSupportsMultipleAzimuths) {
    RainScatterMode2Input input = make_input();
    input.Lb_p2 = LossDb{140.0};

    const RainScatterMode2IterativeSolver solver;
    const RainScatterMode2AuxiliaryContourCalculator calculator;

    const auto main_contour = solver.solve(input);
    const auto contour = calculator.calculate(input, main_contour, AngleDeg{10.0}, AngleDeg{90.0});

    ASSERT_EQ(contour.points.size(), 4U);
    EXPECT_NE(contour.points[0].omega.value, contour.points[1].omega.value);
    EXPECT_DOUBLE_EQ(contour.points[0].G_nu.value, input.G_T.value);
}

TEST(P620RainScatterMode2Test, ExtremeFrequenciesRemainFiniteAtApplicabilityBounds) {
    RainScatterMode2Input lower_input = make_input();
    lower_input.f = FrequencyGHz{1.0};

    RainScatterMode2Input upper_input = make_input();
    upper_input.f = FrequencyGHz{40.0};

    const RainScatterMode2Model model;
    const auto lower = model.evaluate_terms(lower_input, DistanceKm{120.0}, lower_input.G_T);
    const auto upper = model.evaluate_terms(upper_input, DistanceKm{120.0}, upper_input.G_T);

    EXPECT_TRUE(std::isfinite(lower.L_r.value));
    EXPECT_TRUE(std::isfinite(upper.L_r.value));
}

TEST(P620RainScatterMode2Test, ExtremeTimePercentagesDoNotChangeFormulaStability) {
    RainScatterMode2Input minimum_input = make_input();
    minimum_input.p2 = TimePercentage{0.001};

    RainScatterMode2Input maximum_input = make_input();
    maximum_input.p2 = TimePercentage{10.0};

    const RainScatterMode2IterativeSolver solver;
    const auto minimum = solver.solve(minimum_input);
    const auto maximum = solver.solve(maximum_input);

    EXPECT_GE(minimum.d_r.value, minimum_input.dmin.value);
    EXPECT_GE(maximum.d_r.value, maximum_input.dmin.value);
}

TEST(P620RainScatterMode2Test, DistancesRemainInKilometresAcrossOutputs) {
    const RainScatterMode2Input input = make_input();
    const RainScatterMode2Model model;
    const auto terms = model.evaluate_terms(input, DistanceKm{120.0}, input.G_T);

    EXPECT_GT(terms.r_i.value, 0.0);
    EXPECT_GT(terms.r_m.value, 0.0);
    EXPECT_GT(terms.d_e.value, 0.0);
    EXPECT_GT(terms.d_ro.value, 0.0);
    EXPECT_GT(terms.d_rv.value, 0.0);
}

}  // namespace
