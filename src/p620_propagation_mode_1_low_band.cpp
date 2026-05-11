#include "p620_propagation_mode_1_low_band.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

namespace p620 {
namespace {

constexpr double kMinimumFrequencyGHz = 0.1;
constexpr double kMaximumFrequencyGHz = 0.79;
constexpr double kMinimumP1Percent = 1.0;
constexpr double kMaximumP1Percent = 50.0;
constexpr double kMinimumPositive = 1.0e-12;

// Equation (16)
constexpr double kEquation16ConstantDb = 142.8;
constexpr double kEquation16FrequencyMultiplier = 20.0;
constexpr double kEquation16TimeMultiplier = 10.0;
constexpr double kEquation16DistanceMultiplier = 0.1;

// Equation (17a)
constexpr double kEquation17aLogDistanceMultiplier = 49.91;
constexpr double kEquation17aDistanceOffset = 1840.0;
constexpr double kEquation17aFrequencyPowerOne = 1.76;
constexpr double kEquation17aMultiplierTwo = 1.195;
constexpr double kEquation17aFrequencyPowerTwo = 0.393;
constexpr double kEquation17aLogTimePower = 1.38;
constexpr double kEquation17aDistancePower = 0.597;
constexpr double kEquation17aDistanceSlope = 0.01;
constexpr double kEquation17aDistanceOffsetTwo = 70.0;
constexpr double kEquation17aFrequencyOffset = 0.1581;
constexpr double kEquation17aLinearDistanceOffset = 0.02;
constexpr double kEquation17aQuadraticTimeMultiplier = 2.0e-5;
constexpr double kEquation17aQuadraticDistanceTimeMultiplier = 9.72e-9;
constexpr double kEquation17ConstantDb = 20.2;

// Equation (17b)
constexpr double kEquation17bLogDistanceMultiplier = 49.343;
constexpr double kEquation17bDistanceOffset = 1840.0;
constexpr double kEquation17bFrequencyPower = 1.58;
constexpr double kEquation17bMultiplierTwo = 1.266;
constexpr double kEquation17bLogTimeBase = 0.468;
constexpr double kEquation17bLogTimeFrequencySlope = 2.598;
constexpr double kEquation17bDistancePower = 0.453;
constexpr double kEquation17bDistanceSlope = 0.037;
constexpr double kEquation17bDistanceOffsetTwo = 70.0;
constexpr double kEquation17bFrequencyOffset = 0.1581;
constexpr double kEquation17bQuadraticDistanceCubicTimeMultiplier = 1.95e-10;

// Equation (18)
constexpr double kEquation18ExponentialMultiplier = 5.5;
constexpr double kEquation18DistanceRatioPower = 1.1;

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::invalid_argument(message);
    }
}

double clamp_positive(double value) {
    if (!std::isfinite(value)) {
        throw std::invalid_argument("Encountered a non-finite value.");
    }
    return std::max(value, kMinimumPositive);
}

double log10_base_10(double value) {
    return std::log10(clamp_positive(value));
}

LossDb make_loss(double value) {
    return LossDb{value};
}

bool is_land(PropagationMode1LowBandPathClassification classification) {
    switch (classification) {
    case PropagationMode1LowBandPathClassification::Inland:
        return true;
    case PropagationMode1LowBandPathClassification::ColdSea:
    case PropagationMode1LowBandPathClassification::WarmSea:
        return false;
    }

    throw std::invalid_argument("Unsupported path classification.");
}

bool is_warm_sea(PropagationMode1LowBandPathClassification classification) {
    switch (classification) {
    case PropagationMode1LowBandPathClassification::Inland:
    case PropagationMode1LowBandPathClassification::ColdSea:
        return false;
    case PropagationMode1LowBandPathClassification::WarmSea:
        return true;
    }

    throw std::invalid_argument("Unsupported path classification.");
}

void validate_input(const PropagationMode1LowBandInput& input) {
    require(input.profile != nullptr, "profile must not be null.");
    require(
        input.f.value >= kMinimumFrequencyGHz && input.f.value <= kMaximumFrequencyGHz,
        "f must be in the range 0.1 GHz to 0.79 GHz.");
    require(
        input.p1.value >= kMinimumP1Percent && input.p1.value <= kMaximumP1Percent,
        "p1 must be in the range 1% to 50%.");
    require(input.dmin.value >= 0.0, "dmin must be non-negative.");
    require(input.dmax1.value >= input.dmin.value, "dmax1 must be greater than or equal to dmin.");
    require(input.s.value > 0.0, "s must be positive.");
    require(std::isfinite(input.Lb_p1.value), "Lb_p1 must be finite.");
    require(std::isfinite(input.A_h.value), "A_h must be finite.");
}

LossDb evaluate_Lbl(const PropagationMode1LowBandInput& input, DistanceKm di) {
    // Equation (16)
    return make_loss(
        kEquation16ConstantDb +
        kEquation16FrequencyMultiplier * log10_base_10(input.f.value) +
        kEquation16TimeMultiplier * log10_base_10(input.p1.value) +
        kEquation16DistanceMultiplier * di.value);
}

LossDb evaluate_Lbs_cold_sea(const PropagationMode1LowBandInput& input, DistanceKm di) {
    // Equation (17a)
    return make_loss(
        kEquation17aLogDistanceMultiplier *
            log10_base_10(
                di.value +
                kEquation17aDistanceOffset * std::pow(input.f.value, kEquation17aFrequencyPowerOne)) +
        kEquation17aMultiplierTwo * std::pow(input.f.value, kEquation17aFrequencyPowerTwo) *
            std::pow(log10_base_10(input.p1.value), kEquation17aLogTimePower) *
            std::pow(di.value, kEquation17aDistancePower) +
        (kEquation17aDistanceSlope * di.value - kEquation17aDistanceOffsetTwo) *
            (input.f.value - kEquation17aFrequencyOffset) +
        (kEquation17aLinearDistanceOffset -
         kEquation17aQuadraticTimeMultiplier * std::pow(input.p1.value, 2.0)) *
            di.value +
        kEquation17aQuadraticDistanceTimeMultiplier * std::pow(di.value, 2.0) *
            std::pow(input.p1.value, 2.0) +
        kEquation17ConstantDb);
}

LossDb evaluate_Lbs_warm_sea(const PropagationMode1LowBandInput& input, DistanceKm di) {
    // Equation (17b)
    return make_loss(
        kEquation17bLogDistanceMultiplier *
            log10_base_10(
                di.value +
                kEquation17bDistanceOffset * std::pow(input.f.value, kEquation17bFrequencyPower)) +
        kEquation17bMultiplierTwo *
            std::pow(
                log10_base_10(input.p1.value),
                kEquation17bLogTimeBase + kEquation17bLogTimeFrequencySlope * input.f.value) *
            std::pow(di.value, kEquation17bDistancePower) +
        (kEquation17bDistanceSlope * di.value - kEquation17bDistanceOffsetTwo) *
            (input.f.value - kEquation17bFrequencyOffset) +
        kEquation17bQuadraticDistanceCubicTimeMultiplier * std::pow(di.value, 2.0) *
            std::pow(input.p1.value, 3.0) +
        kEquation17ConstantDb);
}

LossDb evaluate_Lbs(
    const PropagationMode1LowBandInput& input,
    DistanceKm di,
    PropagationMode1LowBandPathClassification effective_sea_classification) {
    switch (effective_sea_classification) {
    case PropagationMode1LowBandPathClassification::ColdSea:
        return evaluate_Lbs_cold_sea(input, di);
    case PropagationMode1LowBandPathClassification::WarmSea:
        return evaluate_Lbs_warm_sea(input, di);
    case PropagationMode1LowBandPathClassification::Inland:
        throw std::invalid_argument("A sea classification is required to evaluate Lbs.");
    }

    throw std::invalid_argument("Unsupported path classification.");
}

}  // namespace

SegmentedPropagationMode1LowBandPathProfile::SegmentedPropagationMode1LowBandPathProfile(
    std::vector<PropagationMode1LowBandPathSegment> segments)
    : segments_(std::move(segments)) {
    require(!segments_.empty(), "segments must not be empty.");
    for (const PropagationMode1LowBandPathSegment& segment : segments_) {
        require(segment.length.value > 0.0, "All segment lengths must be positive.");
    }
}

PropagationMode1LowBandPathPoint SegmentedPropagationMode1LowBandPathProfile::point_at(
    DistanceKm di) const {
    require(di.value >= 0.0, "di must be non-negative.");

    double remaining_distance = di.value;
    double total_available_distance = 0.0;
    double current_land_run = 0.0;
    double longest_land_run = 0.0;
    bool has_land = false;
    bool has_sea = false;
    bool has_warm_sea = false;

    for (const PropagationMode1LowBandPathSegment& segment : segments_) {
        total_available_distance += segment.length.value;
        if (remaining_distance <= 0.0) {
            break;
        }

        const double covered_length = std::min(segment.length.value, remaining_distance);
        if (is_land(segment.classification)) {
            has_land = true;
            current_land_run += covered_length;
            longest_land_run = std::max(longest_land_run, current_land_run);
        } else {
            has_sea = true;
            has_warm_sea = has_warm_sea || is_warm_sea(segment.classification);
            current_land_run = 0.0;
        }

        remaining_distance -= covered_length;
    }

    require(
        di.value <= total_available_distance,
        "The segmented path profile does not cover the requested distance di.");

    PropagationMode1LowBandPathPoint point{};
    point.di = di;
    point.d_tm = DistanceKm{longest_land_run};
    point.all_inland = has_land && !has_sea;
    point.all_sea = has_sea && !has_land;
    point.mixed_land_sea = has_land && has_sea;
    point.effective_sea_classification =
        has_warm_sea ? PropagationMode1LowBandPathClassification::WarmSea
                     : PropagationMode1LowBandPathClassification::ColdSea;

    if (point.all_inland) {
        point.effective_sea_classification = PropagationMode1LowBandPathClassification::Inland;
    }

    return point;
}

LossDb PropagationMode1LowBandModel::evaluate_L1(const PropagationMode1LowBandInput& input) const {
    validate_input(input);

    // Equation (14)
    return make_loss(input.Lb_p1.value - input.A_h.value);
}

PropagationMode1LowBandIterationResult PropagationMode1LowBandModel::evaluate_iteration(
    const PropagationMode1LowBandInput& input,
    std::size_t i) const {
    validate_input(input);

    PropagationMode1LowBandIterationResult result{};
    result.i = i;

    // Equation (15)
    result.di = DistanceKm{input.dmin.value + static_cast<double>(i) * input.s.value};

    const PropagationMode1LowBandPathPoint point = input.profile->point_at(result.di);
    result.d_tm = point.d_tm;
    result.effective_sea_classification = point.effective_sea_classification;
    result.all_inland = point.all_inland;
    result.all_sea = point.all_sea;
    result.mixed_land_sea = point.mixed_land_sea;

    result.Lbl = evaluate_Lbl(input, result.di);
    if (!result.all_inland) {
        result.Lbs = evaluate_Lbs(input, result.di, result.effective_sea_classification);
    }

    if (result.all_inland) {
        result.L2 = result.Lbl;
    } else if (result.all_sea) {
        result.L2 = result.Lbs;
    } else {
        // Equation (18)
        const double interpolation_factor =
            1.0 -
            std::exp(
                -kEquation18ExponentialMultiplier *
                std::pow(result.d_tm.value / clamp_positive(result.di.value), kEquation18DistanceRatioPower));
        result.L2 = make_loss(
            result.Lbs.value + interpolation_factor * (result.Lbl.value - result.Lbs.value));
    }

    result.threshold_met = result.L2.value >= evaluate_L1(input).value;
    result.reached_dmax1 = result.di.value >= input.dmax1.value;
    return result;
}

PropagationMode1LowBandIterativeSolver::PropagationMode1LowBandIterativeSolver(
    PropagationMode1LowBandModel model)
    : model_(std::move(model)) {}

PropagationMode1LowBandOutput PropagationMode1LowBandIterativeSolver::solve(
    const PropagationMode1LowBandInput& input) const {
    validate_input(input);

    PropagationMode1LowBandOutput output{};
    output.L1 = model_.evaluate_L1(input);

    for (std::size_t i = 0;; ++i) {
        PropagationMode1LowBandIterationResult iteration = model_.evaluate_iteration(input, i);
        output.iterations.push_back(iteration);

        if (iteration.threshold_met || iteration.reached_dmax1) {
            output.d1 = iteration.di;
            output.reached_dmax1 = iteration.reached_dmax1 && !iteration.threshold_met;
            output.final_iteration_index = i;
            break;
        }
    }

    return output;
}

}  // namespace p620
