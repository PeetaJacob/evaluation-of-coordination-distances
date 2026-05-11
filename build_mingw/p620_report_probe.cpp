#include <iostream>
#include <memory>
#include <vector>
#include "p620_propagation_mode_1_low_band.h"
#include "p620_propagation_mode_1.h"
#include "p620_propagation_mode_1_60_to_105.h"
#include "p620_rain_scatter_mode_2.h"

class FixedGainAntennaPattern final : public p620::TerrestrialAntennaPattern {
public:
    explicit FixedGainAntennaPattern(p620::GainDb gain) : gain_(gain) {}
    p620::GainDb gain(p620::AngleDeg) const override { return gain_; }
private:
    p620::GainDb gain_;
};

int main() {
    auto low_profile = std::make_shared<p620::SegmentedPropagationMode1LowBandPathProfile>(
        std::vector<p620::PropagationMode1LowBandPathSegment>{{p620::PropagationMode1LowBandPathClassification::Inland, p620::DistanceKm{50.0}}});
    p620::PropagationMode1LowBandInput low_input{.f=p620::FrequencyGHz{0.4},.p1=p620::TimePercentage{10.0},.dmin=p620::DistanceKm{10.0},.dmax1=p620::DistanceKm{30.0},.s=p620::DistanceKm{1.0},.Lb_p1=p620::LossDb{161.0},.A_h=p620::LossDb{15.0},.profile=low_profile};
    p620::PropagationMode1LowBandIterativeSolver low_solver;
    const auto low_output = low_solver.solve(low_input);
    std::cout << "LOW_BAND d1=" << low_output.d1.value << " km, L1=" << low_output.L1.value << " dB, L2_final=" << low_output.iterations.back().L2.value << " dB\n";

    auto mid_profile = std::make_shared<p620::VectorPropagationMode1Profile>(std::vector<p620::PropagationMode1Point>{{p620::DistanceKm{10.0}, p620::WaterVapourDensityGm3{6.0}, p620::DistanceKm{4.0}, p620::DistanceKm{2.0}}, {p620::DistanceKm{11.0}, p620::WaterVapourDensityGm3{6.1}, p620::DistanceKm{4.1}, p620::DistanceKm{2.0}}, {p620::DistanceKm{12.0}, p620::WaterVapourDensityGm3{6.2}, p620::DistanceKm{4.2}, p620::DistanceKm{2.0}}});
    p620::PropagationMode1Input mid_input{.f=p620::FrequencyGHz{6.0},.p1=p620::TimePercentage{0.1},.dmin=p620::DistanceKm{10.0},.dmax1=p620::DistanceKm{20.0},.Lb_p1=p620::LossDb{150.0},.A_h=p620::LossDb{5.0},.theta_h=p620::AngleDeg{1.0},.N0=p620::Refractivity{320.0},.beta_p=p620::Dimensionless{0.5},.zeta_r=p620::AngleDeg{45.0},.d_c=p620::DistanceKm{5.0},.rho_0=p620::WaterVapourDensityGm3{7.0},.rho_dmin=p620::WaterVapourDensityGm3{6.0},.profile=mid_profile};
    p620::PropagationMode1IterativeSolver mid_solver;
    const auto mid_output = mid_solver.solve(mid_input);
    std::cout << "MID_BAND d1=" << mid_output.d1.value << " km, L3=" << mid_output.L3.value << " dB, L4=" << mid_output.L4.value << " dB, L5=" << mid_output.L5.value << " dB, L6=" << mid_output.L6.value << " dB\n";

    p620::PropagationMode1_60To105Input mm_input{.f=p620::FrequencyGHz{60.0},.p=p620::TimePercentage{0.1},.dmin=p620::DistanceKm{10.0},.dmax1=p620::DistanceKm{20.0},.s=p620::DistanceKm{1.0},.A_h=p620::LossDb{5.0},.Lb_p=p620::LossDb{158.8},.Lbq_p=p620::LossDb{163.2},.contour_type=p620::PropagationMode1_60To105ContourType::MainOrSupplementary,.d1=p620::DistanceKm{12.0}};
    p620::PropagationMode1_60To105IterativeSolver mm_solver;
    const auto mm_output = mm_solver.solve(mm_input);
    std::cout << "MMWAVE d1=" << mm_output.d1.value << " km, L9=" << mm_output.L9.value << " dB, gamma_gm=" << mm_output.precomputation.absorption.gamma_gm.value << " dB/km\n";

    p620::RainScatterMode2Input rain_input{.f=p620::FrequencyGHz{18.0},.p2=p620::TimePercentage{0.01},.dmin=p620::DistanceKm{55.0},.s=p620::DistanceKm{1.0},.dmax2=p620::DistanceKm{360.0},.R_p2=p620::RainRateMmPerHour{5.0},.gamma_R=p620::SpecificAttenuationDbPerKm{0.85},.h_R=p620::HeightKm{4.5},.rho=p620::WaterVapourDensityGm3{7.5},.epsilon=p620::AngleDeg{12.0},.epsilon_s=p620::AngleDeg{12.0},.G_T=p620::GainDb{42.0},.Lb_p2=p620::LossDb{185.0},.r_E=p620::DistanceKm{8500.0},.antenna_pattern=std::make_shared<FixedGainAntennaPattern>(p620::GainDb{42.0})};
    p620::RainScatterMode2IterativeSolver rain_solver;
    const auto rain_output = rain_solver.solve(rain_input);
    std::cout << "RAIN_SCATTER dr=" << rain_output.d_r.value << " km, de=" << rain_output.d_e.value << " km, Lr=" << rain_output.L_r.value << " dB, terminated_by_Lr=" << rain_output.terminated_by_L_r << ", terminated_by_dmin=" << rain_output.terminated_by_dmin << "\n";
    return 0;
}
