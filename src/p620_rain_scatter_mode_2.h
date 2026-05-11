#pragma once

#include <cstddef>
#include <memory>
#include <vector>

#include "p620_common_types.h"

namespace p620 {

class TerrestrialAntennaPattern {
public:
    virtual ~TerrestrialAntennaPattern() = default;

    virtual GainDb gain(AngleDeg nu) const = 0;
};

struct RainScatterMode2Input final {
    FrequencyGHz f{};
    TimePercentage p2{};
    DistanceKm dmin{};
    DistanceKm s{};
    DistanceKm dmax2{};
    RainRateMmPerHour R_p2{};
    SpecificAttenuationDbPerKm gamma_R{};
    HeightKm h_R{};
    WaterVapourDensityGm3 rho{};
    AngleDeg epsilon{};
    AngleDeg epsilon_s{};
    GainDb G_T{};
    LossDb Lb_p2{};
    DistanceKm r_E{};
    std::shared_ptr<const TerrestrialAntennaPattern> antenna_pattern{};
};

struct RainScatterMode2FormulaTerms final {
    DistanceKm d_c{};
    Dimensionless eta{};
    DistanceKm r_m{};
    SpecificAttenuationDbPerKm gamma_o{};
    SpecificAttenuationDbPerKm gamma_wv{};
    DistanceKm r_i{};
    HeightKm h_m{};
    AngleRad delta{};
    DistanceKm r_t{};
    DistanceKm r_r{};
    DistanceKm d_e{};
    HeightKm h_c{};
    LossDb Gamma_2{};
    LossDb Gamma_1{};
    Dimensionless Gamma_b{};
    Dimensionless Gamma_a{};
    Dimensionless C_b{};
    Dimensionless C_a{};
    Dimensionless C{};
    Dimensionless S{};
    LossDb ten_log_S{};
    DistanceKm d_to{};
    DistanceKm d_tv{};
    DistanceKm d_ro{};
    DistanceKm d_rv{};
    LossDb A_g{};
    GainDb G_T{};
    LossDb L_r{};
};

struct RainScatterMode2IterationResult final {
    std::size_t i{};
    RainScatterMode2FormulaTerms terms{};
    bool L_r_below_Lb_p2{};
    bool r_i_below_dmin{};
};

struct RainScatterMode2MainContourResult final {
    DistanceKm d_r{};
    DistanceKm d_e{};
    LossDb L_r{};
    bool terminated_by_L_r{};
    bool terminated_by_dmin{};
    std::vector<RainScatterMode2IterationResult> iterations{};
};

struct RainScatterMode2AuxiliaryContourPoint final {
    AngleDeg omega{};
    AngleDeg psi_1{};
    AngleDeg psi_2{};
    AngleDeg psi{};
    AngleDeg nu{};
    AngleDeg theta_d{};
    DistanceKm r_b{};
    DistanceKm d{};
    GainDb G_nu{};
    LossDb L_r{};
    bool coincides_with_main_contour{};
    bool coincides_with_dmin{};
};

struct RainScatterMode2AuxiliaryContourResult final {
    AngleDeg phi{};
    DistanceKm b{};
    std::vector<RainScatterMode2AuxiliaryContourPoint> points{};
};

class RainScatterMode2Model final {
public:
    RainScatterMode2FormulaTerms evaluate_terms(
        const RainScatterMode2Input& input,
        DistanceKm r_i,
        GainDb G_T) const;

    LossDb evaluate_loss(
        const RainScatterMode2Input& input,
        DistanceKm r_i,
        GainDb G_T) const;
};

class RainScatterMode2IterativeSolver final {
public:
    explicit RainScatterMode2IterativeSolver(RainScatterMode2Model model = {});

    RainScatterMode2MainContourResult solve(const RainScatterMode2Input& input) const;

private:
    RainScatterMode2Model model_;
};

class RainScatterMode2AuxiliaryContourCalculator final {
public:
    explicit RainScatterMode2AuxiliaryContourCalculator(RainScatterMode2Model model = {});

    RainScatterMode2AuxiliaryContourResult calculate(
        const RainScatterMode2Input& input,
        const RainScatterMode2MainContourResult& main_contour,
        AngleDeg phi,
        AngleDeg omega_step) const;

private:
    RainScatterMode2Model model_;
};

}  // namespace p620
