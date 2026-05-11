#pragma once

#include <cstddef>
#include <vector>

#include "p620_common_types.h"

namespace p620 {

enum class PropagationMode1_60To105ContourType {
    MainOrSupplementary,
    Auxiliary,
};

struct PropagationMode1_60To105Input final {
    FrequencyGHz f{};
    TimePercentage p{};
    DistanceKm dmin{};
    DistanceKm dmax1{};
    DistanceKm s{};
    LossDb A_h{};
    LossDb Lb_p{};
    LossDb Lbq_p{};
    PropagationMode1_60To105ContourType contour_type{};
    DistanceKm d1{};
};

struct PropagationMode1_60To105Absorption final {
    SpecificAttenuationDbPerKm gamma_om{};
    SpecificAttenuationDbPerKm gamma_wm{};
    SpecificAttenuationDbPerKm gamma_gm{};
};

struct PropagationMode1_60To105Precomputation final {
    PropagationMode1_60To105Absorption absorption{};
    LossDb L7{};
    LossDb L8{};
    LossDb L8q{};
    LossDb target_loss{};
    DistanceKm target_distance_limit{};
};

struct PropagationMode1_60To105IterationResult final {
    std::size_t i{};
    DistanceKm di{};
    LossDb L9{};
    bool threshold_met{};
    bool reached_distance_limit{};
};

struct PropagationMode1_60To105Output final {
    PropagationMode1_60To105ContourType contour_type{};
    PropagationMode1_60To105Precomputation precomputation{};
    std::vector<PropagationMode1_60To105IterationResult> iterations{};
    DistanceKm d1{};
    DistanceKm dq{};
    DistanceKm di_final{};
    LossDb L9{};
    bool reached_distance_limit{};
    std::size_t final_iteration_index{};
};

class PropagationMode1_60To105AbsorptionCalculator final {
public:
    SpecificAttenuationDbPerKm gamma_om(FrequencyGHz f) const;

    SpecificAttenuationDbPerKm gamma_wm(FrequencyGHz f) const;

    PropagationMode1_60To105Absorption calculate(FrequencyGHz f) const;
};

class PropagationMode1_60To105Model final {
public:
    PropagationMode1_60To105Model() = default;

    explicit PropagationMode1_60To105Model(
        PropagationMode1_60To105AbsorptionCalculator absorption_calculator);

    PropagationMode1_60To105Precomputation precompute(
        const PropagationMode1_60To105Input& input) const;

    PropagationMode1_60To105IterationResult evaluate_iteration(
        const PropagationMode1_60To105Input& input,
        const PropagationMode1_60To105Precomputation& precomputation,
        std::size_t i) const;

private:
    PropagationMode1_60To105AbsorptionCalculator absorption_calculator_;
};

class PropagationMode1_60To105IterativeSolver final {
public:
    PropagationMode1_60To105IterativeSolver() = default;

    explicit PropagationMode1_60To105IterativeSolver(PropagationMode1_60To105Model model);

    PropagationMode1_60To105Output solve(const PropagationMode1_60To105Input& input) const;

private:
    PropagationMode1_60To105Model model_;
};

}  // namespace p620
