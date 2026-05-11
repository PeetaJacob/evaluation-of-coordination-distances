#pragma once

#include <cstddef>
#include <memory>
#include <vector>

#include "p620_common_types.h"

namespace p620 {

struct PropagationMode1Point final {
    DistanceKm di{};
    WaterVapourDensityGm3 rhoi{};
    DistanceKm dlm{};
    DistanceKm dtm{};
};

class PropagationMode1Profile {
public:
    virtual ~PropagationMode1Profile() = default;

    virtual PropagationMode1Point point_at(std::size_t i, DistanceKm di) const = 0;
};

struct PropagationMode1Input final {
    FrequencyGHz f{};
    TimePercentage p1{};
    DistanceKm dmin{};
    DistanceKm dmax1{};
    LossDb Lb_p1{};
    LossDb A_h{};
    AngleDeg theta_h{};
    Refractivity N0{};
    Dimensionless beta_p{};
    AngleDeg zeta_r{};
    DistanceKm d_c{};
    WaterVapourDensityGm3 rho_0{};
    WaterVapourDensityGm3 rho_dmin{};
    std::shared_ptr<const PropagationMode1Profile> profile{};
};

struct PropagationMode1Precomputation final {
    SpecificAttenuationDbPerKm gamma_o{};
    SpecificAttenuationDbPerKm gamma_wt{};
    SpecificAttenuationDbPerKm gamma_d{};
    LossDb A_w{};
    LossDb A_c{};
    LossDb A1{};
    LossDb L3{};
    LossDb L_f{};
    LossDb A2{};
    LossDb L4{};
    Dimensionless epsilonL{};
};

struct PropagationMode1IterationResult final {
    std::size_t i{};
    DistanceKm di{};
    WaterVapourDensityGm3 rhoi{};
    DistanceKm dlm{};
    DistanceKm dtm{};
    SpecificAttenuationDbPerKm gamma_w_rhoi{};
    LossDb Ag{};
    Dimensionless tau{};
    Dimensionless mu1{};
    Dimensionless mu2{};
    Dimensionless mu4{};
    Dimensionless beta{};
    Dimensionless Gamma{};
    LossDb L5{};
    LossDb L6{};
    bool ducting_condition_met{};
    bool troposcatter_condition_met{};
};

struct PropagationMode1Output final {
    PropagationMode1Precomputation precomputation{};
    std::vector<PropagationMode1IterationResult> iterations{};
    DistanceKm d1{};
    LossDb L3{};
    LossDb L4{};
    LossDb L5{};
    LossDb L6{};
    bool reached_dmax1{};
    std::size_t final_iteration_index{};
};

class PropagationMode1Model final {
public:
    PropagationMode1Precomputation precompute(const PropagationMode1Input& input) const;

    SpecificAttenuationDbPerKm gamma_w(
        FrequencyGHz f,
        WaterVapourDensityGm3 rho) const;

    PropagationMode1IterationResult evaluate_iteration(
        const PropagationMode1Input& input,
        const PropagationMode1Precomputation& precomputation,
        std::size_t i,
        LossDb sum_gamma_w_rho_n_times_s) const;
};

class PropagationMode1IterativeSolver final {
public:
    explicit PropagationMode1IterativeSolver(PropagationMode1Model model = {});

    PropagationMode1Output solve(const PropagationMode1Input& input) const;

private:
    PropagationMode1Model model_;
};

class VectorPropagationMode1Profile final : public PropagationMode1Profile {
public:
    explicit VectorPropagationMode1Profile(std::vector<PropagationMode1Point> points);

    PropagationMode1Point point_at(std::size_t i, DistanceKm di) const override;

private:
    std::vector<PropagationMode1Point> points_;
};

}  // namespace p620
