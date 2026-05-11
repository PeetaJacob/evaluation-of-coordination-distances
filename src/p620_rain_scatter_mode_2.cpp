#include "p620_rain_scatter_mode_2.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>

namespace p620 {
namespace {

constexpr double kMode2MinimumFrequencyGHz = 1.0;
constexpr double kMode2MaximumFrequencyGHz = 40.5;
constexpr double kMode2MinimumP2Percent = 0.001;
constexpr double kMode2MaximumP2Percent = 10.0;
constexpr double kMode2MinimumRainRateMmPerHour = 0.1;
constexpr double kMode2MinimumDistanceKm = 55.0;
constexpr double kRecommendedMainIterationStepKm = 1.0;
constexpr double kAuxiliaryIterationStepKm = 0.2;
constexpr double kMainContourTerrestrialGainDb = 42.0;
constexpr double kDefaultEffectiveEarthRadiusKm = 8500.0;
constexpr double kMinimumPositive = 1.0e-12;
constexpr double kAngleTolerance = 1.0e-12;
constexpr double kFullCircleDeg = 360.0;
constexpr double kHalfCircleDeg = 180.0;
constexpr double kMainContourPageFactor = 2.0;

// Equation (52)
constexpr double kEquation52RainCellDiameterCoefficient = 3.3;
constexpr double kEquation52RainCellDiameterExponent = -0.08;

// Equation (53)
constexpr double kEquation53EtaExponent = 0.19;

// Equation (54)
constexpr double kEquation54ScalingDistanceCoefficient = 600.0;
constexpr double kEquation54ScalingDistanceRainRateExponent = -0.5;

// Equation (55)
constexpr double kEquation55DryAirConstantA = 7.19e-3;
constexpr double kEquation55DryAirConstantB = 6.09;
constexpr double kEquation55DryAirOffsetB = 0.227;
constexpr double kEquation55DryAirConstantC = 4.81;
constexpr double kEquation55DryAirOffsetC = 57.0;
constexpr double kEquation55DryAirOffsetD = 1.5;
constexpr double kEquation55DryAirScale = 1.0e-3;

// Equation (56)
constexpr double kEquation56WaterVapourConstantA = 0.050;
constexpr double kEquation56WaterVapourConstantB = 0.0021;
constexpr double kEquation56WaterVapourConstantC = 3.6;
constexpr double kEquation56WaterVapourOffsetC = 22.2;
constexpr double kEquation56WaterVapourOffsetD = 8.5;
constexpr double kEquation56WaterVapourScale = 1.0e-4;

// Equation (68), Equation (69), Equation (70)
constexpr double kEquation68To70AttenuationToNeper = 0.23;

// Equation (70)
constexpr double kEquation70ScatterTransferCoefficient = 4.34;

// Equation (71)
constexpr double kEquation71IceScatterTransferCoefficient = 0.67;
constexpr double kEquation71IceDecayPerKm = 1.5;

// Equation (73)
constexpr double kEquation73MinimumFrequencyGHz = 10.0;
constexpr double kEquation73MaximumFrequencyGHz = 40.0;
constexpr double kEquation73Coefficient = 0.005;
constexpr double kEquation73FrequencyExponent = 1.7;
constexpr double kEquation73RainRateExponent = 0.4;

// Equation (74a)
constexpr double kEquation74aThresholdKm = 270.0;
constexpr double kEquation74aBelowThresholdScale = 0.9;
constexpr double kEquation74aAboveThresholdOffsetKm = 243.0;
constexpr double kEquation74aAboveThresholdSlope = 0.4;

// Equation (74b)
constexpr double kEquation74bThresholdKm = 220.0;
constexpr double kEquation74bBelowThresholdScale = 0.85;
constexpr double kEquation74bAboveThresholdOffsetKm = 187.0;
constexpr double kEquation74bAboveThresholdSlope = 0.4;

// Equation (75a), Equation (75b)
constexpr double kEquation75aRainToEarthDryAirScale = 0.8;
constexpr double kEquation75bRainToEarthWaterVapourScale = 0.5;

// Equation (77)
constexpr double kEquation77ConstantDb = 173.0;
constexpr double kEquation77RiMultiplier = 20.0;
constexpr double kEquation77FrequencyMultiplier = -20.0;
constexpr double kEquation77RainRateMultiplier = -14.0;
constexpr double kEquation77ScatterTransferMultiplier = -10.0;

double clamp_positive(double value) {
    if (!std::isfinite(value)) {
        throw std::invalid_argument("Encountered a non-finite numeric value.");
    }
    return std::max(value, kMinimumPositive);
}

double clamp_unit_interval(double value) {
    if (!std::isfinite(value)) {
        throw std::invalid_argument("Encountered a non-finite trigonometric argument.");
    }
    return std::clamp(value, -1.0, 1.0);
}

double log10_base_10(double value) {
    return std::log10(clamp_positive(value));
}

double to_radians(double angle_degrees) {
    return angle_degrees * std::numbers::pi_v<double> / kHalfCircleDeg;
}

double to_degrees(double angle_radians) {
    return angle_radians * kHalfCircleDeg / std::numbers::pi_v<double>;
}

double sin_degrees(double angle_degrees) {
    return std::sin(to_radians(angle_degrees));
}

double cos_degrees(double angle_degrees) {
    return std::cos(to_radians(angle_degrees));
}

double tan_degrees(double angle_degrees) {
    return std::tan(to_radians(angle_degrees));
}

double cot_degrees(double angle_degrees) {
    const double sine = sin_degrees(angle_degrees);
    if (std::abs(sine) <= kAngleTolerance) {
        throw std::invalid_argument("cot(angle) is numerically unstable for the supplied angle.");
    }
    return cos_degrees(angle_degrees) / sine;
}

double wrap_degrees(double angle_degrees) {
    double wrapped = std::fmod(angle_degrees, kFullCircleDeg);
    if (wrapped < 0.0) {
        wrapped += kFullCircleDeg;
    }
    return wrapped;
}

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::invalid_argument(message);
    }
}

void validate_main_input(const RainScatterMode2Input& input) {
    require(
        input.f.value >= kMode2MinimumFrequencyGHz && input.f.value <= kMode2MaximumFrequencyGHz,
        "f must be in the hydrometeor scatter applicability range 1 GHz to 40.5 GHz.");
    require(
        input.p2.value >= kMode2MinimumP2Percent && input.p2.value <= kMode2MaximumP2Percent,
        "p2 must be in the range 0.001% to 10%.");
    require(input.dmin.value > 0.0, "dmin must be positive.");
    require(input.s.value > 0.0, "s must be positive.");
    require(input.dmax2.value > 0.0, "dmax2 must be positive.");
    require(input.R_p2.value >= 0.0, "R_p2 must be non-negative.");
    require(input.gamma_R.value > 0.0, "gamma_R must be positive.");
    require(input.h_R.value >= 0.0, "h_R must be non-negative.");
    require(input.rho.value >= 0.0, "rho must be non-negative.");
    require(input.r_E.value > 0.0, "r_E must be positive.");
    require(std::isfinite(input.Lb_p2.value), "Lb_p2 must be finite.");
    require(std::isfinite(input.G_T.value), "G_T must be finite.");
    require(
        std::abs(input.s.value - kRecommendedMainIterationStepKm) <= kAngleTolerance,
        "s must be exactly 1 km for the main iterative solver.");
    require(
        std::abs(input.dmin.value - kMode2MinimumDistanceKm) <= kAngleTolerance,
        "dmin must be 55 km for propagation mode (2).");

    const double sin_epsilon = sin_degrees(input.epsilon.value);
    const double cos_epsilon = cos_degrees(input.epsilon.value);
    require(
        sin_epsilon > kAngleTolerance,
        "epsilon must be strictly positive and sufficiently far from 0 degrees.");
    require(
        std::abs(1.0 - cos_epsilon) > kAngleTolerance,
        "epsilon is too small for stable evaluation of equation (70).");
    require(
        sin_degrees(input.epsilon_s.value) > kAngleTolerance,
        "epsilon_s must be strictly positive and sufficiently far from 0 degrees.");
}

RainRateMmPerHour normalized_rain_rate(const RainScatterMode2Input& input) {
    return RainRateMmPerHour{std::max(input.R_p2.value, kMode2MinimumRainRateMmPerHour)};
}

Dimensionless make_dimensionless(double value) {
    return Dimensionless{value};
}

DistanceKm make_distance(double value) {
    return DistanceKm{value};
}

HeightKm make_height(double value) {
    return HeightKm{value};
}

SpecificAttenuationDbPerKm make_specific_attenuation(double value) {
    return SpecificAttenuationDbPerKm{value};
}

LossDb make_loss(double value) {
    return LossDb{value};
}

GainDb make_gain(double value) {
    return GainDb{value};
}

AngleDeg make_angle_deg(double value) {
    return AngleDeg{value};
}

AngleRad make_angle_rad(double value) {
    return AngleRad{value};
}

double auxiliary_distance_from_main_contour(
    const RainScatterMode2MainContourResult& main_contour) {
    return kMainContourPageFactor * main_contour.d_e.value;
}

}  // namespace

RainScatterMode2FormulaTerms RainScatterMode2Model::evaluate_terms(
    const RainScatterMode2Input& input,
    DistanceKm r_i,
    GainDb G_T) const {
    validate_main_input(input);
    require(r_i.value > 0.0, "r_i must be positive.");

    const RainRateMmPerHour R_p2 = normalized_rain_rate(input);

    RainScatterMode2FormulaTerms terms{};
    terms.r_i = r_i;
    terms.G_T = G_T;

    // Equation (52)
    terms.d_c = make_distance(
        kEquation52RainCellDiameterCoefficient *
        std::pow(R_p2.value, kEquation52RainCellDiameterExponent));

    // Equation (53)
    terms.eta = make_dimensionless(
        std::pow(R_p2.value + 1.0, kEquation53EtaExponent));

    // Equation (54)
    terms.r_m = make_distance(
        kEquation54ScalingDistanceCoefficient *
        std::pow(R_p2.value, kEquation54ScalingDistanceRainRateExponent) *
        std::pow(10.0, -terms.eta.value));

    // Equation (55)
    terms.gamma_o = make_specific_attenuation(
        (kEquation55DryAirConstantA +
         kEquation55DryAirConstantB /
             (std::pow(input.f.value, 2.0) + kEquation55DryAirOffsetB) +
         kEquation55DryAirConstantC /
             (std::pow(input.f.value - kEquation55DryAirOffsetC, 2.0) +
              kEquation55DryAirOffsetD)) *
        std::pow(input.f.value, 2.0) * kEquation55DryAirScale);

    // Equation (56)
    terms.gamma_wv = make_specific_attenuation(
        (kEquation56WaterVapourConstantA +
         kEquation56WaterVapourConstantB * input.rho.value +
         kEquation56WaterVapourConstantC /
             (std::pow(input.f.value - kEquation56WaterVapourOffsetC, 2.0) +
              kEquation56WaterVapourOffsetD)) *
        std::pow(input.f.value, 2.0) * input.rho.value *
        kEquation56WaterVapourScale);

    // Equation (60)
    terms.delta = make_angle_rad(r_i.value / input.r_E.value);
    terms.h_m = make_height(
        input.r_E.value * ((1.0 / std::cos(terms.delta.value)) - 1.0));

    // Equation (62)
    terms.r_t = make_distance(
        terms.h_m.value *
        std::sqrt(1.0 + 2.0 * input.r_E.value / clamp_positive(terms.h_m.value)));

    // Equation (63)
    terms.r_r = make_distance(
        std::sqrt(
            std::pow(input.r_E.value * sin_degrees(input.epsilon.value), 2.0) +
            std::pow(terms.h_m.value, 2.0) +
            2.0 * terms.h_m.value * input.r_E.value) -
        input.r_E.value * sin_degrees(input.epsilon.value));

    // Equation (64)
    terms.d_e = make_distance(
        input.r_E.value *
        std::asin(
            clamp_unit_interval(
                terms.r_r.value /
                clamp_positive(terms.h_m.value + input.r_E.value) *
                cos_degrees(input.epsilon.value))));

    const double h_m_plus_d_c_tan_epsilon =
        terms.h_m.value + terms.d_c.value * tan_degrees(input.epsilon.value);

    // Equation (65)
    if (input.h_R.value <= terms.h_m.value) {
        terms.h_c = make_height(terms.h_m.value);
    } else if (input.h_R.value < h_m_plus_d_c_tan_epsilon) {
        terms.h_c = make_height(input.h_R.value);
    } else {
        terms.h_c = make_height(h_m_plus_d_c_tan_epsilon);
    }

    // Equation (66)
    terms.Gamma_2 = make_loss(
        input.gamma_R.value * terms.r_m.value *
        (1.0 - std::exp(-terms.r_t.value / clamp_positive(terms.r_m.value))));

    // Equation (67)
    if (terms.h_m.value <= input.h_R.value) {
        terms.Gamma_1 = make_loss(
            input.gamma_R.value * terms.r_m.value *
            (1.0 - std::exp(-terms.d_e.value / clamp_positive(terms.r_m.value))));
    } else {
        terms.Gamma_1 = make_loss(
            input.gamma_R.value * terms.r_m.value *
            (std::exp(
                 -((terms.h_m.value - input.h_R.value) * cot_degrees(input.epsilon.value)) /
                 clamp_positive(terms.r_m.value)) -
             std::exp(-terms.d_e.value / clamp_positive(terms.r_m.value))));
    }

    // Equation (68)
    terms.Gamma_b = make_dimensionless(
        std::exp(
            -kEquation68To70AttenuationToNeper *
            (terms.Gamma_1.value / cos_degrees(input.epsilon.value) +
             terms.Gamma_2.value)));

    // Equation (69)
    terms.Gamma_a = make_dimensionless(
        std::exp(
            -kEquation68To70AttenuationToNeper *
            (terms.Gamma_1.value / cos_degrees(input.epsilon.value) +
             input.gamma_R.value * (terms.h_c.value - terms.h_m.value) /
                 sin_degrees(input.epsilon.value))));

    // Equation (70)
    const double C_b_exponent =
        -kEquation68To70AttenuationToNeper * input.gamma_R.value *
        (terms.h_c.value - terms.h_m.value) * sin_degrees(input.epsilon.value) /
        (1.0 - cos_degrees(input.epsilon.value));
    terms.C_b = make_dimensionless(
        kEquation70ScatterTransferCoefficient /
        (input.gamma_R.value * (1.0 + cos_degrees(input.epsilon.value))) *
        (1.0 - std::exp(C_b_exponent)));

    // Equation (71)
    terms.C_a = make_dimensionless(
        kEquation71IceScatterTransferCoefficient /
        sin_degrees(input.epsilon_s.value) *
        (std::exp(-kEquation71IceDecayPerKm * (terms.h_c.value - input.h_R.value)) -
         std::exp(
             -kEquation71IceDecayPerKm *
             (terms.h_m.value - input.h_R.value +
              terms.d_c.value * tan_degrees(input.epsilon.value)))));

    // Equation (72)
    terms.C = make_dimensionless(
        terms.Gamma_b.value * terms.C_b.value +
        terms.Gamma_a.value * terms.C_a.value);

    // Equation (73)
    if (input.f.value < kEquation73MinimumFrequencyGHz || terms.C_b.value == 0.0) {
        terms.ten_log_S = make_loss(0.0);
        terms.S = make_dimensionless(1.0);
    } else {
        require(
            input.f.value <= kEquation73MaximumFrequencyGHz,
            "Equation (73) is defined only up to 40 GHz for non-zero Rayleigh deviation.");
        terms.ten_log_S = make_loss(
            kEquation73Coefficient *
            std::pow(input.f.value - kEquation73MinimumFrequencyGHz, kEquation73FrequencyExponent) *
            std::pow(R_p2.value, kEquation73RainRateExponent));
        terms.S = make_dimensionless(std::pow(10.0, terms.ten_log_S.value / 10.0));
    }

    // Equation (74a)
    if (terms.r_t.value < kEquation74aThresholdKm) {
        terms.d_to = make_distance(kEquation74aBelowThresholdScale * terms.r_t.value);
    } else {
        terms.d_to = make_distance(
            kEquation74aAboveThresholdOffsetKm +
            kEquation74aAboveThresholdSlope * (terms.r_t.value - kEquation74aThresholdKm));
    }

    // Equation (74b)
    if (terms.r_t.value < kEquation74bThresholdKm) {
        terms.d_tv = make_distance(kEquation74bBelowThresholdScale * terms.r_t.value);
    } else {
        terms.d_tv = make_distance(
            kEquation74bAboveThresholdOffsetKm +
            kEquation74bAboveThresholdSlope * (terms.r_t.value - kEquation74bThresholdKm));
    }

    // Equation (75a)
    terms.d_ro = make_distance(kEquation75aRainToEarthDryAirScale * terms.r_r.value);

    // Equation (75b)
    terms.d_rv = make_distance(kEquation75bRainToEarthWaterVapourScale * terms.r_r.value);

    // Equation (76)
    terms.A_g = make_loss(
        terms.gamma_o.value * (terms.d_to.value + terms.d_ro.value) +
        terms.gamma_wv.value * (terms.d_tv.value + terms.d_rv.value));

    // Equation (77)
    terms.L_r = make_loss(
        kEquation77ConstantDb +
        kEquation77RiMultiplier * log10_base_10(r_i.value) +
        kEquation77FrequencyMultiplier * log10_base_10(input.f.value) -
        14.0 * log10_base_10(R_p2.value) +
        kEquation77ScatterTransferMultiplier * log10_base_10(terms.C.value) +
        terms.ten_log_S.value - G_T.value + terms.A_g.value);

    return terms;
}

LossDb RainScatterMode2Model::evaluate_loss(
    const RainScatterMode2Input& input,
    DistanceKm r_i,
    GainDb G_T) const {
    return evaluate_terms(input, r_i, G_T).L_r;
}

RainScatterMode2IterativeSolver::RainScatterMode2IterativeSolver(RainScatterMode2Model model)
    : model_(std::move(model)) {}

RainScatterMode2MainContourResult RainScatterMode2IterativeSolver::solve(
    const RainScatterMode2Input& input) const {
    validate_main_input(input);

    RainScatterMode2MainContourResult result{};

    bool have_previous_iteration = false;
    RainScatterMode2IterationResult previous_iteration{};

    for (std::size_t i = 0;; ++i) {
        const DistanceKm r_i{input.dmax2.value - static_cast<double>(i) * input.s.value};
        const bool r_i_below_dmin = r_i.value < input.dmin.value;

        if (r_i_below_dmin) {
            result.terminated_by_dmin = true;
            if (have_previous_iteration) {
                result.d_r = previous_iteration.terms.r_i;
                result.d_e = previous_iteration.terms.d_e;
                result.L_r = previous_iteration.terms.L_r;
            } else {
                const RainScatterMode2FormulaTerms terms_at_dmin =
                    model_.evaluate_terms(input, input.dmin, input.G_T);
                result.d_r = input.dmin;
                result.d_e = terms_at_dmin.d_e;
                result.L_r = terms_at_dmin.L_r;
            }
            break;
        }

        RainScatterMode2IterationResult iteration{};
        iteration.i = i;
        iteration.terms = model_.evaluate_terms(input, r_i, input.G_T);
        iteration.L_r_below_Lb_p2 = iteration.terms.L_r.value < input.Lb_p2.value;
        iteration.r_i_below_dmin = false;
        result.iterations.push_back(iteration);

        if (iteration.L_r_below_Lb_p2) {
            result.terminated_by_L_r = true;
            if (have_previous_iteration) {
                result.d_r = previous_iteration.terms.r_i;
                result.d_e = previous_iteration.terms.d_e;
                result.L_r = previous_iteration.terms.L_r;
            } else {
                result.d_r = iteration.terms.r_i;
                result.d_e = iteration.terms.d_e;
                result.L_r = iteration.terms.L_r;
            }
            break;
        }

        previous_iteration = iteration;
        have_previous_iteration = true;
    }

    if (result.d_r.value < input.dmin.value) {
        result.d_r = input.dmin;
        const RainScatterMode2FormulaTerms terms_at_dmin =
            model_.evaluate_terms(input, input.dmin, input.G_T);
        result.d_e = terms_at_dmin.d_e;
        result.L_r = terms_at_dmin.L_r;
    }

    return result;
}

RainScatterMode2AuxiliaryContourCalculator::RainScatterMode2AuxiliaryContourCalculator(
    RainScatterMode2Model model)
    : model_(std::move(model)) {}

RainScatterMode2AuxiliaryContourResult
RainScatterMode2AuxiliaryContourCalculator::calculate(
    const RainScatterMode2Input& input,
    const RainScatterMode2MainContourResult& main_contour,
    AngleDeg phi,
    AngleDeg omega_step) const {
    validate_main_input(input);
    require(input.antenna_pattern != nullptr, "antenna_pattern is required for auxiliary contours.");
    require(omega_step.value > 0.0, "omega_step must be positive.");

    RainScatterMode2AuxiliaryContourResult result{};
    result.phi = phi;
    result.b = make_distance(auxiliary_distance_from_main_contour(main_contour));

    const auto append_point_for_omega = [&](double omega_value_degrees) {
        RainScatterMode2AuxiliaryContourPoint point{};
        point.omega = make_angle_deg(wrap_degrees(omega_value_degrees));

        double r_b = main_contour.d_r.value;
        bool coincides_with_main_contour = false;
        bool coincides_with_dmin = false;

        auto recalculate_psi = [&](double current_r_b) {
            const double numerator = result.b.value * sin_degrees(point.omega.value);
            const double denominator_1 =
                2.0 * current_r_b - result.b.value * cos_degrees(point.omega.value);
            const double denominator_2 =
                2.0 * current_r_b + result.b.value * cos_degrees(point.omega.value);

            // Equation (78)
            point.psi_1 = make_angle_deg(to_degrees(std::atan2(numerator, denominator_1)));

            // Equation (79)
            point.psi_2 = make_angle_deg(to_degrees(std::atan2(numerator, denominator_2)));

            // Equation (80)
            point.psi = make_angle_deg(point.psi_1.value + point.psi_2.value);
        };

        recalculate_psi(r_b);
        if (point.psi.value > phi.value) {
            coincides_with_main_contour = true;
        } else {
            while (true) {
                r_b -= kAuxiliaryIterationStepKm;
                recalculate_psi(r_b);

                const double d_candidate =
                    0.5 * result.b.value * sin_degrees(point.omega.value) /
                    clamp_positive(sin_degrees(point.psi_2.value));
                if (d_candidate < input.dmin.value) {
                    coincides_with_dmin = true;
                    break;
                }

                point.nu = make_angle_deg(phi.value - point.psi.value);
                point.G_nu = input.antenna_pattern->gain(point.nu);
                point.L_r = model_.evaluate_loss(input, make_distance(r_b), point.G_nu);
                if (point.L_r.value < input.Lb_p2.value) {
                    r_b += kAuxiliaryIterationStepKm;
                    recalculate_psi(r_b);
                    point.nu = make_angle_deg(phi.value - point.psi.value);
                    point.G_nu = input.antenna_pattern->gain(point.nu);
                    point.L_r = model_.evaluate_loss(input, make_distance(r_b), point.G_nu);
                    break;
                }
            }
        }

        point.r_b = make_distance(r_b);
        point.coincides_with_main_contour = coincides_with_main_contour;
        point.coincides_with_dmin = coincides_with_dmin;

        if (!coincides_with_dmin) {
            // Equation (81)
            point.d = make_distance(
                0.5 * result.b.value * sin_degrees(point.omega.value) /
                clamp_positive(sin_degrees(point.psi_2.value)));
        } else {
            point.d = input.dmin;
        }

        // Equation (82)
        point.theta_d = make_angle_deg(wrap_degrees(point.omega.value - point.psi_2.value));

        if (coincides_with_main_contour) {
            point.nu = make_angle_deg(phi.value - point.psi.value);
            point.G_nu = input.antenna_pattern->gain(point.nu);
            point.L_r = model_.evaluate_loss(input, main_contour.d_r, point.G_nu);
            point.r_b = main_contour.d_r;
        } else if (coincides_with_dmin) {
            point.nu = make_angle_deg(phi.value - point.psi.value);
            point.G_nu = input.antenna_pattern->gain(point.nu);
            point.L_r = model_.evaluate_loss(input, input.dmin, point.G_nu);
        }

        result.points.push_back(point);
    };

    for (double omega_value = 0.0; omega_value <= kHalfCircleDeg + kAngleTolerance;
         omega_value += omega_step.value) {
        append_point_for_omega(omega_value);
    }

    if (omega_step.value < kHalfCircleDeg) {
        for (double omega_value = kHalfCircleDeg + omega_step.value;
             omega_value < kFullCircleDeg - kAngleTolerance;
             omega_value += omega_step.value) {
            append_point_for_omega(omega_value);
        }
    }

    return result;
}

}  // namespace p620
