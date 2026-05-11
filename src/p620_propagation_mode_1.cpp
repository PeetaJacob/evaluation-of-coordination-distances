#include "p620_propagation_mode_1.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>

namespace p620 {
namespace {

constexpr double kLog10MinimumArgument = 1.0e-12;
constexpr double kPow10MinimumExponentArgument = 1.0e-300;
constexpr double kFrequencyLowerBoundGHz = 0.79;
constexpr double kFrequencyUpperBoundGHz = 60.0;
constexpr double kP1MinimumPercent = 0.001;
constexpr double kP1MaximumPercent = 50.0;
constexpr double kRecommendedStepKm = 1.0;
constexpr double kProfileDistanceToleranceKm = 1.0e-9;
constexpr double kGammaOWarmResonanceGHz = 57.0;
constexpr double kGammaOWarmResonanceOffset = 1.50;
constexpr double kGammaOWarmFrequencyBoundaryGHz = 56.77;
constexpr double kGammaOWarmBase = 7.19e-3;
constexpr double kGammaOWarmTerm1 = 6.09;
constexpr double kGammaOWarmTerm1Offset = 0.227;
constexpr double kGammaOWarmTerm2 = 4.81;
constexpr double kGammaOWarmScale = 1.0e-3;
constexpr double kGammaOHighFrequencyDbPerKm = 10.0;
constexpr double kGammaWRhoBase = 0.050;
constexpr double kGammaWRhoSlope = 0.0021;
constexpr double kGammaWResonanceGHz = 22.2;
constexpr double kGammaWResonanceOffset = 8.5;
constexpr double kGammaWResonanceTerm = 3.6;
constexpr double kGammaWScale = 1.0e-4;
constexpr double kTroposcatterWaterVapourDensityGm3 = 3.0;
constexpr double kGammaDFactor = 0.05;
constexpr double kDirectCouplingNumeratorDb = -6.0;
constexpr double kA1BaseDb = 122.43;
constexpr double kA1FrequencyTermDb = 16.5;
constexpr double kEpsilonLValue = 8.5;
constexpr double kLfFirstTermDb = 25.0;
constexpr double kLfSecondTermDb = 2.5;
constexpr double kLfReferenceFrequencyGHz = 2.0;
constexpr double kA2BaseDb = 187.36;
constexpr double kA2ThetaFactorDbPerDeg = 10.0;
constexpr double kA2N0FactorDb = 0.15;
constexpr double kA2P1FactorDb = 10.1;
constexpr double kA2P1ReferencePercent = 50.0;
constexpr double kA2P1Exponent = 0.7;
constexpr double kTauCoefficient = 4.12e-4;
constexpr double kTauExponent = 2.4;
constexpr double kMu1Base = 1.0e16;
constexpr double kMu1DtmSlope = 6.6;
constexpr double kMu1SecondBase = 10.0;
constexpr double kMu1SecondExponentBase = 0.496;
constexpr double kMu1SecondExponentTau = 0.354;
constexpr double kMu1SecondPower = 5.0;
constexpr double kMu1OuterPower = 0.2;
constexpr double kMuUpperLimit = 1.0;
constexpr double kSigmaBase = -0.6;
constexpr double kSigmaDistanceFactor = 1.0e-9;
constexpr double kSigmaDistanceExponent = 3.1;
constexpr double kSigmaLowerLimit = -3.4;
constexpr double kMu2Base = 2.48e-4;
constexpr double kMu2DistancePower = 2.0;
constexpr double kZetaRThresholdDeg = 70.0;
constexpr double kMu4ExponentBase = -0.935;
constexpr double kMu4ExponentSlope = 0.0176;
constexpr double kMu4HighLatitudeFactor = 0.3;
constexpr double kGammaNumerator = 1.076;
constexpr double kGammaDenominatorBase = 2.0058;
constexpr double kGammaDenominatorPower = 1.012;
constexpr double kGammaExpBase = 9.51;
constexpr double kGammaExpSlope = 4.8;
constexpr double kGammaExpQuadratic = 0.198;
constexpr double kGammaExpScale = 1.0e-6;
constexpr double kGammaDistanceExponent = 1.13;
constexpr double kL5SlopeBase = 1.2;
constexpr double kL5SlopeDistanceFactor = 3.7e-3;
constexpr double kL5PowerFactor = 12.0;
constexpr double kL6DistanceFactor = 20.0;
constexpr double kL6ScatterScale = 5.73e-4;
constexpr double kL6ScatterBase = 112.0;
constexpr double kL6ScatterCosineFactor = 15.0;
constexpr double kDegreesToRadians = 3.14159265358979323846264338327950288 / 180.0;

double clamp_positive(double value, double minimum = kLog10MinimumArgument) {
    if (!std::isfinite(value)) {
        throw std::invalid_argument("Non-finite positive argument encountered.");
    }
    return std::max(value, minimum);
}

double log10_base_10(double value) {
    return std::log10(clamp_positive(value));
}

double pow10_base_10(double exponent) {
    return std::pow(10.0, exponent);
}

double cosine_from_degrees(double angle_deg) {
    return std::cos(angle_deg * kDegreesToRadians);
}

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::invalid_argument(message);
    }
}

void validate_input(const PropagationMode1Input& input) {
    require(input.profile != nullptr, "PropagationMode1Input.profile must not be null.");
    require(input.f.value >= kFrequencyLowerBoundGHz && input.f.value <= kFrequencyUpperBoundGHz,
            "Frequency f must be in the range 0.79 GHz to 60 GHz.");
    require(input.p1.value >= kP1MinimumPercent && input.p1.value <= kP1MaximumPercent,
            "Time percentage p1 must be in the range 0.001% to 50%.");
    require(input.dmin.value >= 0.0, "dmin must be non-negative.");
    require(input.dmax1.value >= input.dmin.value, "dmax1 must be greater than or equal to dmin.");
    require(input.d_c.value >= 0.0, "d_c must be non-negative.");
    require(input.Lb_p1.value == input.Lb_p1.value, "Lb_p1 must be finite.");
    require(std::isfinite(input.A_h.value), "A_h must be finite.");
    require(std::isfinite(input.theta_h.value), "theta_h must be finite.");
    require(std::isfinite(input.N0.value), "N0 must be finite.");
    require(std::isfinite(input.zeta_r.value), "zeta_r must be finite.");
    require(input.rho_0.value >= 0.0, "rho_0 must be non-negative.");
    require(input.rho_dmin.value >= 0.0, "rho_dmin must be non-negative.");
    require(input.beta_p.value > 0.0, "beta_p must be positive.");
}

LossDb make_loss(double value) {
    return LossDb{value};
}

SpecificAttenuationDbPerKm make_specific_attenuation(double value) {
    return SpecificAttenuationDbPerKm{value};
}

Dimensionless make_dimensionless(double value) {
    return Dimensionless{value};
}

}  // namespace

VectorPropagationMode1Profile::VectorPropagationMode1Profile(std::vector<PropagationMode1Point> points)
    : points_(std::move(points)) {}

PropagationMode1Point VectorPropagationMode1Profile::point_at(std::size_t i, DistanceKm di) const {
    if (i >= points_.size()) {
        throw std::out_of_range("Requested iteration point is not available in the profile.");
    }
    const PropagationMode1Point& point = points_[i];
    require(std::abs(point.di.value - di.value) <= kProfileDistanceToleranceKm,
            "Profile point distance di does not match the solver iteration distance.");
    return point;
}

SpecificAttenuationDbPerKm PropagationMode1Model::gamma_w(
    FrequencyGHz f,
    WaterVapourDensityGm3 rho) const {
    require(rho.value >= 0.0, "rho must be non-negative.");

    // Equation (21)
    const double denominator =
        std::pow(f.value - kGammaWResonanceGHz, 2.0) + kGammaWResonanceOffset;
    const double gamma_w_value =
        (kGammaWRhoBase + (kGammaWRhoSlope * rho.value) + (kGammaWResonanceTerm / denominator)) *
        std::pow(f.value, 2.0) * rho.value * kGammaWScale;

    return make_specific_attenuation(gamma_w_value);
}

PropagationMode1Precomputation PropagationMode1Model::precompute(
    const PropagationMode1Input& input) const {
    validate_input(input);

    PropagationMode1Precomputation result{};

    if (input.f.value <= kGammaOWarmFrequencyBoundaryGHz) {
        // Equation (20a)
        const double gamma_o_value =
            (kGammaOWarmBase +
             (kGammaOWarmTerm1 / (std::pow(input.f.value, 2.0) + kGammaOWarmTerm1Offset)) +
             (kGammaOWarmTerm2 /
              (std::pow(input.f.value - kGammaOWarmResonanceGHz, 2.0) +
               kGammaOWarmResonanceOffset))) *
            std::pow(input.f.value, 2.0) * kGammaOWarmScale;
        result.gamma_o = make_specific_attenuation(gamma_o_value);
    } else {
        // Equation (20b)
        result.gamma_o = make_specific_attenuation(kGammaOHighFrequencyDbPerKm);
    }

    // Equation (22a)
    result.gamma_wt = gamma_w(input.f, WaterVapourDensityGm3{kTroposcatterWaterVapourDensityGm3});

    // Equation (22b)
    const WaterVapourDensityGm3 rho_mean{
        (input.rho_0.value + input.rho_dmin.value) / 2.0,
    };
    const SpecificAttenuationDbPerKm gamma_w_rho_mean = gamma_w(input.f, rho_mean);
    result.A_w = make_loss(input.dmin.value * gamma_w_rho_mean.value);

    // Equation (23)
    result.gamma_d = make_specific_attenuation(kGammaDFactor * std::cbrt(input.f.value));

    // Equation (24)
    result.A_c = make_loss(kDirectCouplingNumeratorDb / (1.0 + input.d_c.value));

    // Equation (25)
    result.A1 = make_loss(
        kA1BaseDb + (kA1FrequencyTermDb * log10_base_10(input.f.value)) + input.A_h.value +
        result.A_c.value + result.A_w.value);

    // Equation (26)
    result.L3 = make_loss(input.Lb_p1.value - result.A1.value);

    // Equation (27)
    result.epsilonL = make_dimensionless(kEpsilonLValue);

    // Equation (28)
    const double log_f = log10_base_10(input.f.value);
    const double log_f_over_2 = log10_base_10(input.f.value / kLfReferenceFrequencyGHz);
    result.L_f = make_loss((kLfFirstTermDb * log_f) - (kLfSecondTermDb * std::pow(log_f_over_2, 2.0)));

    // Equation (29)
    const double p1_ratio = clamp_positive(input.p1.value / kA2P1ReferencePercent);
    result.A2 = make_loss(
        kA2BaseDb + (kA2ThetaFactorDbPerDeg * input.theta_h.value) + result.L_f.value -
        (kA2N0FactorDb * input.N0.value) -
        (kA2P1FactorDb * std::pow(-log10_base_10(p1_ratio), kA2P1Exponent)));

    // Equation (30)
    result.L4 = make_loss(input.Lb_p1.value - result.A2.value);

    return result;
}

PropagationMode1IterationResult PropagationMode1Model::evaluate_iteration(
    const PropagationMode1Input& input,
    const PropagationMode1Precomputation& precomputation,
    std::size_t i,
    LossDb sum_gamma_w_rho_n_times_s) const {
    PropagationMode1IterationResult result{};
    result.i = i;

    // Equation (31)
    result.di = DistanceKm{input.dmin.value + (static_cast<double>(i) * kRecommendedStepKm)};

    const PropagationMode1Point point = input.profile->point_at(i, result.di);
    result.rhoi = point.rhoi;
    result.dlm = point.dlm;
    result.dtm = point.dtm;

    result.gamma_w_rhoi = gamma_w(input.f, point.rhoi);

    // Equation (32)
    result.Ag = make_loss(
        (precomputation.gamma_o.value + precomputation.gamma_d.value) * result.di.value +
        sum_gamma_w_rho_n_times_s.value);

    // Equation (33)
    const double tau_value =
        1.0 - std::exp(-(kTauCoefficient * std::pow(point.dlm.value, kTauExponent)));
    result.tau = make_dimensionless(tau_value);

    // Equation (34)
    const double mu1_first_term = pow10_base_10(-point.dtm.value / (16.0 - (kMu1DtmSlope * tau_value)));
    const double mu1_second_exponent =
        (kMu1SecondExponentBase + (kMu1SecondExponentTau * tau_value)) * kMu1SecondPower;
    const double mu1_second_term = pow10_base_10(mu1_second_exponent);
    const double mu1_value =
        std::min(std::pow(mu1_first_term + mu1_second_term, kMu1OuterPower), kMuUpperLimit);
    result.mu1 = make_dimensionless(mu1_value);

    // Equation (35)
    const double sigma_value_unclamped =
        kSigmaBase - (precomputation.epsilonL.value * kSigmaDistanceFactor *
                      std::pow(result.di.value, kSigmaDistanceExponent) * tau_value);
    const double sigma_value = std::max(sigma_value_unclamped, kSigmaLowerLimit);

    // Equation (36)
    const double mu2_base =
        kMu2Base * std::pow(result.di.value, kMu2DistancePower);
    const double mu2_value = std::min(std::pow(clamp_positive(mu2_base, kPow10MinimumExponentArgument), sigma_value),
                                       kMuUpperLimit);
    result.mu2 = make_dimensionless(mu2_value);

    // Equation (37a) and Equation (37b)
    const double log_mu1 = log10_base_10(result.mu1.value);
    if (input.zeta_r.value <= kZetaRThresholdDeg) {
        const double exponent = (kMu4ExponentBase + (kMu4ExponentSlope * input.zeta_r.value)) * log_mu1;
        result.mu4 = make_dimensionless(pow10_base_10(exponent));
    } else {
        result.mu4 = make_dimensionless(pow10_base_10(kMu4HighLatitudeFactor * log_mu1));
    }

    // Equation (38)
    result.beta = make_dimensionless(
        input.beta_p.value * result.mu1.value * result.mu2.value * result.mu4.value);

    const double beta_safe = clamp_positive(result.beta.value);
    const double log_beta = log10_base_10(beta_safe);

    // Equation (39)
    const double gamma_denominator =
        std::pow(clamp_positive(kGammaDenominatorBase - log_beta), kGammaDenominatorPower);
    const double gamma_exponent =
        -((kGammaExpBase - (kGammaExpSlope * log_beta) +
          (kGammaExpQuadratic * std::pow(log_beta, 2.0))) *
          kGammaExpScale * std::pow(result.di.value, kGammaDistanceExponent));
    result.Gamma = make_dimensionless((kGammaNumerator / gamma_denominator) * std::exp(gamma_exponent));

    const double p1_over_beta = clamp_positive(input.p1.value / beta_safe);

    // Equation (40)
    result.L5 = make_loss(
        result.Ag.value +
        (kL5SlopeBase + (kL5SlopeDistanceFactor * result.di.value)) * log10_base_10(p1_over_beta) +
        (kL5PowerFactor * std::pow(p1_over_beta, -result.Gamma.value)));

    // Equation (41)
    const double cosine_term = cosine_from_degrees(2.0 * input.zeta_r.value);
    result.L6 = make_loss(
        (kL6DistanceFactor * log10_base_10(result.di.value)) +
        (kL6ScatterScale * (kL6ScatterBase - (kL6ScatterCosineFactor * cosine_term)) *
         result.di.value) +
        ((precomputation.gamma_o.value + precomputation.gamma_wt.value) * result.di.value));

    result.ducting_condition_met = result.L5.value >= precomputation.L3.value;
    result.troposcatter_condition_met = result.L6.value >= precomputation.L4.value;

    return result;
}

PropagationMode1IterativeSolver::PropagationMode1IterativeSolver(PropagationMode1Model model)
    : model_(std::move(model)) {}

PropagationMode1Output PropagationMode1IterativeSolver::solve(const PropagationMode1Input& input) const {
    validate_input(input);

    PropagationMode1Output output{};
    output.precomputation = model_.precompute(input);
    output.L3 = output.precomputation.L3;
    output.L4 = output.precomputation.L4;

    // For Equation (32), the summation is represented explicitly as a 1 km running accumulation.
    LossDb sum_gamma_w_rho_n_times_s{0.0};
    std::size_t i = 0;

    while (true) {
        const DistanceKm di{input.dmin.value + (static_cast<double>(i) * kRecommendedStepKm)};
        const PropagationMode1Point point = input.profile->point_at(i, di);
        const SpecificAttenuationDbPerKm gamma_w_rhoi = model_.gamma_w(input.f, point.rhoi);
        sum_gamma_w_rho_n_times_s.value += gamma_w_rhoi.value * kRecommendedStepKm;

        PropagationMode1IterationResult iteration =
            model_.evaluate_iteration(input, output.precomputation, i, sum_gamma_w_rho_n_times_s);
        output.iterations.push_back(iteration);

        const bool both_conditions_met =
            iteration.ducting_condition_met && iteration.troposcatter_condition_met;
        const bool reached_dmax1 = iteration.di.value >= input.dmax1.value;

        if (both_conditions_met || reached_dmax1) {
            output.d1 = iteration.di;
            output.L5 = iteration.L5;
            output.L6 = iteration.L6;
            output.reached_dmax1 = reached_dmax1;
            output.final_iteration_index = i;
            break;
        }

        ++i;
    }

    return output;
}

}  // namespace p620
