#include "p620_propagation_mode_1_60_to_105.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

namespace p620 {
namespace {

constexpr double kMinimumFrequencyGHz = 60.0;
constexpr double kMaximumFrequencyGHz = 105.0;
constexpr double kDryAirFormulaUpperLimitGHz = 63.26;
constexpr double kMinimumTimePercentage = 0.001;
constexpr double kMaximumTimePercentage = 50.0;
constexpr double kRequiredIterationStepKm = 1.0;
constexpr double kMinimumPositive = 1.0e-12;
constexpr double kDistanceToleranceKm = 1.0e-12;

// Equation (43a)
constexpr double kEquation43aTerm1Base = 2.0e-4;
constexpr double kEquation43aTerm1FrequencyFactor = 1.2e-5;
constexpr double kEquation43aTerm1FrequencyExponent = 1.5;
constexpr double kEquation43aTerm2Numerator = 4.0;
constexpr double kEquation43aTerm2FrequencyOffsetGHz = 63.0;
constexpr double kEquation43aTerm2DenominatorOffset = 0.936;
constexpr double kEquation43aTerm3Numerator = 0.28;
constexpr double kEquation43aTerm3FrequencyOffsetGHz = 118.75;
constexpr double kEquation43aTerm3DenominatorOffset = 1.771;
constexpr double kEquation43aScale = 6.24e-4;

// Equation (43b)
constexpr double kEquation43bGammaOmDbPerKm = 10.0;

// Equation (44)
constexpr double kEquation44Base = 0.039;
constexpr double kEquation44FrequencyFactor = 7.7e-4;
constexpr double kEquation44FrequencyExponent = 0.5;
constexpr double kEquation44Scale = 2.369e-4;

// Equation (46)
constexpr double kEquation46ConstantDb = 92.5;
constexpr double kEquation46FrequencyMultiplier = 20.0;

// Equation (48)
constexpr double kEquation48DistanceStepMultiplier = 1.0;

// Equation (49)
constexpr double kEquation49DistanceLogMultiplier = 20.0;
constexpr double kEquation49EnhancementMultiplier = 2.6;
constexpr double kEquation49DistanceDecayKm = 10.0;
constexpr double kPercentageReference = 50.0;

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::invalid_argument(message);
    }
}

double clamp_positive(double value) {
    if (!std::isfinite(value)) {
        throw std::invalid_argument("Encountered a non-finite numeric value.");
    }
    return std::max(value, kMinimumPositive);
}

double log10_base_10(double value) {
    return std::log10(clamp_positive(value));
}

LossDb make_loss(double value) {
    return LossDb{value};
}

DistanceKm make_distance(double value) {
    return DistanceKm{value};
}

SpecificAttenuationDbPerKm make_specific_attenuation(double value) {
    return SpecificAttenuationDbPerKm{value};
}

void validate_input(const PropagationMode1_60To105Input& input) {
    require(
        input.f.value >= kMinimumFrequencyGHz && input.f.value <= kMaximumFrequencyGHz,
        "f must be in the range 60 GHz to 105 GHz.");
    require(
        input.p.value >= kMinimumTimePercentage && input.p.value <= kMaximumTimePercentage,
        "p must be in the range 0.001% to 50%.");
    require(input.dmin.value > 0.0, "dmin must be positive.");
    require(input.dmax1.value >= input.dmin.value, "dmax1 must be greater than or equal to dmin.");
    require(
        std::abs(input.s.value - kRequiredIterationStepKm) <= kDistanceToleranceKm,
        "s must be exactly 1 km.");
    require(std::isfinite(input.A_h.value), "A_h must be finite.");
    require(std::isfinite(input.Lb_p.value), "Lb_p must be finite.");
    require(std::isfinite(input.Lbq_p.value), "Lbq_p must be finite.");

    if (input.contour_type == PropagationMode1_60To105ContourType::Auxiliary) {
        require(input.d1.value >= input.dmin.value, "For auxiliary contours, d1 must be at least dmin.");
    }
}

}  // namespace

SpecificAttenuationDbPerKm PropagationMode1_60To105AbsorptionCalculator::gamma_om(
    FrequencyGHz f) const {
    require(
        f.value >= kMinimumFrequencyGHz && f.value <= kMaximumFrequencyGHz,
        "f must be in the range 60 GHz to 105 GHz.");

    if (f.value <= kDryAirFormulaUpperLimitGHz) {
        // Equation (43a)
        const double term_1 =
            kEquation43aTerm1Base *
            (1.0 - kEquation43aTerm1FrequencyFactor *
                       std::pow(f.value, kEquation43aTerm1FrequencyExponent));
        const double term_2 =
            kEquation43aTerm2Numerator /
            (std::pow(f.value - kEquation43aTerm2FrequencyOffsetGHz, 2.0) +
             kEquation43aTerm2DenominatorOffset);
        const double term_3 =
            kEquation43aTerm3Numerator /
            (std::pow(f.value - kEquation43aTerm3FrequencyOffsetGHz, 2.0) +
             kEquation43aTerm3DenominatorOffset);
        return make_specific_attenuation(
            (term_1 + term_2 + term_3) * std::pow(f.value, 2.0) * kEquation43aScale);
    }

    // Equation (43b)
    return make_specific_attenuation(kEquation43bGammaOmDbPerKm);
}

SpecificAttenuationDbPerKm PropagationMode1_60To105AbsorptionCalculator::gamma_wm(
    FrequencyGHz f) const {
    require(
        f.value >= kMinimumFrequencyGHz && f.value <= kMaximumFrequencyGHz,
        "f must be in the range 60 GHz to 105 GHz.");

    // Equation (44)
    return make_specific_attenuation(
        (kEquation44Base +
         kEquation44FrequencyFactor * std::pow(f.value, kEquation44FrequencyExponent)) *
        std::pow(f.value, 2.0) * kEquation44Scale);
}

PropagationMode1_60To105Absorption PropagationMode1_60To105AbsorptionCalculator::calculate(
    FrequencyGHz f) const {
    PropagationMode1_60To105Absorption result{};
    result.gamma_om = gamma_om(f);
    result.gamma_wm = gamma_wm(f);

    // Equation (45)
    result.gamma_gm =
        make_specific_attenuation(result.gamma_om.value + result.gamma_wm.value);
    return result;
}

PropagationMode1_60To105Model::PropagationMode1_60To105Model(
    PropagationMode1_60To105AbsorptionCalculator absorption_calculator)
    : absorption_calculator_(std::move(absorption_calculator)) {}

PropagationMode1_60To105Precomputation PropagationMode1_60To105Model::precompute(
    const PropagationMode1_60To105Input& input) const {
    validate_input(input);

    PropagationMode1_60To105Precomputation result{};
    result.absorption = absorption_calculator_.calculate(input.f);

    // Equation (46), log base 10
    result.L7 = make_loss(
        kEquation46ConstantDb +
        kEquation46FrequencyMultiplier * log10_base_10(input.f.value) + input.A_h.value);

    // Equation (47a)
    result.L8 = make_loss(input.Lb_p.value - result.L7.value);

    // Equation (47b)
    result.L8q = make_loss(input.Lbq_p.value - result.L7.value);

    if (input.contour_type == PropagationMode1_60To105ContourType::MainOrSupplementary) {
        result.target_loss = result.L8;
        result.target_distance_limit = input.dmax1;
    } else {
        result.target_loss = result.L8q;
        result.target_distance_limit = input.d1;
    }

    return result;
}

PropagationMode1_60To105IterationResult PropagationMode1_60To105Model::evaluate_iteration(
    const PropagationMode1_60To105Input& input,
    const PropagationMode1_60To105Precomputation& precomputation,
    std::size_t i) const {
    validate_input(input);

    PropagationMode1_60To105IterationResult result{};
    result.i = i;

    // Equation (48)
    result.di = make_distance(
        input.dmin.value + static_cast<double>(i) * kEquation48DistanceStepMultiplier * input.s.value);

    const double enhancement_term =
        kEquation49EnhancementMultiplier *
        (1.0 - std::exp(-result.di.value / kEquation49DistanceDecayKm)) *
        log10_base_10(input.p.value / kPercentageReference);

    // Equation (49), all log operations are base 10
    result.L9 = make_loss(
        precomputation.absorption.gamma_gm.value * result.di.value +
        kEquation49DistanceLogMultiplier * log10_base_10(result.di.value) +
        enhancement_term);

    result.threshold_met = result.L9.value >= precomputation.target_loss.value;
    result.reached_distance_limit = result.di.value >= precomputation.target_distance_limit.value;
    return result;
}

PropagationMode1_60To105IterativeSolver::PropagationMode1_60To105IterativeSolver(
    PropagationMode1_60To105Model model)
    : model_(std::move(model)) {}

PropagationMode1_60To105Output PropagationMode1_60To105IterativeSolver::solve(
    const PropagationMode1_60To105Input& input) const {
    validate_input(input);

    PropagationMode1_60To105Output output{};
    output.contour_type = input.contour_type;
    output.precomputation = model_.precompute(input);

    for (std::size_t i = 0;; ++i) {
        PropagationMode1_60To105IterationResult iteration =
            model_.evaluate_iteration(input, output.precomputation, i);
        output.iterations.push_back(iteration);

        if (iteration.threshold_met || iteration.reached_distance_limit) {
            output.di_final = iteration.di;
            output.L9 = iteration.L9;
            output.reached_distance_limit =
                iteration.reached_distance_limit && !iteration.threshold_met;
            output.final_iteration_index = i;

            if (input.contour_type == PropagationMode1_60To105ContourType::MainOrSupplementary) {
                output.d1 = iteration.di;
            } else {
                output.d1 = input.d1;
                output.dq = iteration.di;
            }

            break;
        }
    }

    return output;
}

}  // namespace p620
