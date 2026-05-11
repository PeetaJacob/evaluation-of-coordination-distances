#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "p620_common_types.h"
#include "p620_coordination_contour.h"
#include "p620_gis_path_analysis.h"
#include "p620_propagation_mode_1.h"
#include "p620_rain_scatter_mode_2.h"

namespace {

class DemoAntennaPattern final : public p620::TerrestrialAntennaPattern {
public:
    explicit DemoAntennaPattern(p620::GainDb boresight_gain)
        : boresight_gain_(boresight_gain) {}

    p620::GainDb gain(p620::AngleDeg nu) const override {
        const double off_axis_deg = std::abs(nu.value);
        const double attenuation_db = std::min(off_axis_deg * 0.15, 20.0);
        return p620::GainDb{boresight_gain_.value - attenuation_db};
    }

private:
    p620::GainDb boresight_gain_;
};

class GeneratedPropagationMode1Profile final : public p620::PropagationMode1Profile {
public:
    GeneratedPropagationMode1Profile(
        p620::DistanceKm dmax1,
        p620::WaterVapourDensityGm3 rho_start,
        p620::WaterVapourDensityGm3 rho_end,
        p620::DistanceKm dlm,
        p620::DistanceKm dtm)
        : dmax1_(dmax1),
          rho_start_(rho_start),
          rho_end_(rho_end),
          dlm_(dlm),
          dtm_(dtm) {
        if (dmax1_.value <= 0.0) {
            throw std::invalid_argument("GeneratedPropagationMode1Profile requires dmax1 > 0 km.");
        }
    }

    p620::PropagationMode1Point point_at(std::size_t i, p620::DistanceKm di) const override {
        static_cast<void>(i);

        if (di.value < 0.0 || di.value > dmax1_.value) {
            throw std::out_of_range("Requested iteration distance is outside the generated profile domain.");
        }

        const double ratio = std::clamp(di.value / dmax1_.value, 0.0, 1.0);
        const double rhoi_value =
            rho_start_.value + ((rho_end_.value - rho_start_.value) * ratio);

        return p620::PropagationMode1Point{
            .di = di,
            .rhoi = p620::WaterVapourDensityGm3{rhoi_value},
            .dlm = dlm_,
            .dtm = dtm_,
        };
    }

private:
    p620::DistanceKm dmax1_;
    p620::WaterVapourDensityGm3 rho_start_;
    p620::WaterVapourDensityGm3 rho_end_;
    p620::DistanceKm dlm_;
    p620::DistanceKm dtm_;
};

class ContextAwareMode1Evaluator final : public p620::CoordinationDistanceEvaluator {
public:
    p620::DistanceKm coordination_distance(
        const p620::CoordinationDistanceContext& context) const override {
        constexpr double kMode1Dmax1Km = 120.0;
        constexpr double kMode1RhoStartGm3 = 6.0;
        constexpr double kMode1RhoEndGm3 = 7.2;

        const auto profile = std::make_shared<GeneratedPropagationMode1Profile>(
            p620::DistanceKm{kMode1Dmax1Km},
            p620::WaterVapourDensityGm3{kMode1RhoStartGm3},
            p620::WaterVapourDensityGm3{kMode1RhoEndGm3},
            context.path_analysis.d_lm,
            context.path_analysis.d_tm);

        const p620::PropagationMode1Input input{
            .f = p620::FrequencyGHz{6.0},
            .p1 = p620::TimePercentage{0.1},
            .dmin = p620::DistanceKm{10.0},
            .dmax1 = p620::DistanceKm{kMode1Dmax1Km},
            .Lb_p1 = p620::LossDb{165.0},
            .A_h = p620::LossDb{
                std::max(0.0, context.path_analysis.terrain_shielding.maximum_elevation_angle.value) * 2.0,
            },
            .theta_h = p620::AngleDeg{
                std::max(0.1, context.path_analysis.terrain_shielding.maximum_elevation_angle.value + 0.2),
            },
            .N0 = p620::Refractivity{320.0},
            .beta_p = p620::Dimensionless{0.5},
            .zeta_r = p620::AngleDeg{
                std::abs(context.path_request.earth_station.latitude.value),
            },
            .d_c = context.path_analysis.d_c,
            .rho_0 = p620::WaterVapourDensityGm3{7.0},
            .rho_dmin = p620::WaterVapourDensityGm3{6.0},
            .profile = profile,
        };

        const p620::PropagationMode1IterativeSolver solver;
        const p620::PropagationMode1Output output = solver.solve(input);
        return output.d1;
    }
};

class ContextAwareMode2Evaluator final : public p620::CoordinationDistanceEvaluator {
public:
    explicit ContextAwareMode2Evaluator(std::shared_ptr<const p620::TerrestrialAntennaPattern> antenna_pattern)
        : antenna_pattern_(std::move(antenna_pattern)) {
        if (antenna_pattern_ == nullptr) {
            throw std::invalid_argument("ContextAwareMode2Evaluator requires a non-null antenna pattern.");
        }
    }

    p620::DistanceKm coordination_distance(
        const p620::CoordinationDistanceContext& context) const override {
        const p620::RainScatterMode2Input input{
            .f = p620::FrequencyGHz{10.0},
            .p2 = p620::TimePercentage{0.01},
            .dmin = p620::DistanceKm{55.0},
            .s = p620::DistanceKm{1.0},
            .dmax2 = p620::DistanceKm{context.path_request.path_distance.value},
            .R_p2 = p620::RainRateMmPerHour{8.0},
            .gamma_R = p620::SpecificAttenuationDbPerKm{0.6},
            .h_R = p620::HeightKm{4.5},
            .rho = p620::WaterVapourDensityGm3{7.5},
            .epsilon = p620::AngleDeg{8.0},
            .epsilon_s = p620::AngleDeg{8.0},
            .G_T = p620::GainDb{42.0},
            .Lb_p2 = p620::LossDb{185.0},
            .r_E = p620::DistanceKm{8500.0},
            .antenna_pattern = antenna_pattern_,
        };

        const p620::RainScatterMode2IterativeSolver solver;
        const p620::RainScatterMode2MainContourResult output = solver.solve(input);
        return output.d_r;
    }

private:
    std::shared_ptr<const p620::TerrestrialAntennaPattern> antenna_pattern_;
};

void print_heading(const std::string& text) {
    std::cout << "\n=== " << text << " ===\n";
}

}  // namespace

int main() {
    try {
        print_heading("1. 初始化基础服务");

        const auto elevation_provider = std::make_shared<p620::FunctionElevationProvider>(
            [](const p620::GeoCoordinateDeg& coordinate) {
                const double terrain_height_km =
                    coordinate.longitude.value < 120.20 ? 0.02 : 0.08;
                return p620::HeightKm{terrain_height_km};
            });

        const auto surface_classifier = std::make_shared<p620::FunctionSurfaceClassifier>(
            [](const p620::GeoCoordinateDeg& coordinate) {
                if (coordinate.longitude.value < 120.10) {
                    return p620::SurfaceClass::Land;
                }
                if (coordinate.longitude.value < 120.22) {
                    return p620::SurfaceClass::Sea;
                }
                return p620::SurfaceClass::Land;
            });

        const auto gis_analyzer = std::make_shared<p620::GisPathAnalyzer>(
            elevation_provider,
            surface_classifier);

        const auto antenna_pattern =
            std::make_shared<DemoAntennaPattern>(p620::GainDb{42.0});

        const auto mode_1_evaluator =
            std::make_shared<ContextAwareMode1Evaluator>();
        const auto mode_2_evaluator =
            std::make_shared<ContextAwareMode2Evaluator>(antenna_pattern);

        print_heading("2. 构造输入参数");

        const p620::GeoCoordinateDeg earth_station{
            .latitude = p620::LatitudeDeg{31.2000},
            .longitude = p620::LongitudeDeg{120.0000},
        };

        const p620::GisPathAnalysisOptions gis_options{
            .sample_step = p620::DistanceKm{10.0},
            .coastal_buffer_km = p620::DistanceKm{15.0},
            .station_height_agl = p620::HeightKm{0.03},
            .effective_earth_radius_km = p620::DistanceKm{8500.0},
        };

        const p620::GreatCirclePathRequest single_path_request{
            .earth_station = earth_station,
            .azimuth = p620::AzimuthDeg{90.0},
            .path_distance = p620::DistanceKm{200.0},
        };

        print_heading("3. 运行 GIS 路径分析");

        const p620::GisPathAnalysisResult path_analysis =
            gis_analyzer->analyze(single_path_request, gis_options);

        std::cout << std::fixed << std::setprecision(3);
        std::cout << "d_c  = " << path_analysis.d_c.value << " km\n";
        std::cout << "d_lm = " << path_analysis.d_lm.value << " km\n";
        std::cout << "d_tm = " << path_analysis.d_tm.value << " km\n";
        std::cout << "terrain_shielding.maximum_elevation_angle = "
                  << path_analysis.terrain_shielding.maximum_elevation_angle.value
                  << " degree\n";

        print_heading("4. 运行单方向传播计算");

        const p620::CoordinationDistanceContext context{
            .azimuth = single_path_request.azimuth,
            .path_request = single_path_request,
            .path_analysis = path_analysis,
        };

        const p620::DistanceKm d_mode_1 =
            mode_1_evaluator->coordination_distance(context);
        const p620::DistanceKm d_mode_2 =
            mode_2_evaluator->coordination_distance(context);
        const p620::DistanceKm d_coordination{
            std::max(d_mode_1.value, d_mode_2.value),
        };

        std::cout << "mode (1) coordination distance = " << d_mode_1.value << " km\n";
        std::cout << "mode (2) coordination distance = " << d_mode_2.value << " km\n";
        std::cout << "combined coordination distance = " << d_coordination.value << " km\n";

        print_heading("5. 生成 0°~359° 协调区轮廓");

        const p620::CoordinationContourGenerator contour_generator(
            gis_analyzer,
            mode_1_evaluator,
            mode_2_evaluator);

        const p620::CoordinationContourRequest contour_request{
            .earth_station = earth_station,
            .analysis_distance = p620::DistanceKm{200.0},
            .gis_options = gis_options,
        };

        const p620::CoordinationContourResult contour_result =
            contour_generator.generate(contour_request);

        std::cout << "contour sample count = " << contour_result.samples.size() << '\n';
        std::cout << "polygon vertex count = "
                  << contour_result.polygon.exterior_ring.size() << '\n';
        std::cout << "crosses antimeridian = "
                  << (contour_result.polygon.crosses_antimeridian ? "true" : "false")
                  << '\n';

        print_heading("6. 导出 GeoJSON");

        const p620::CoordinationGeoJsonExporter exporter;
        const std::string geojson =
            exporter.export_feature_collection(contour_result);

        const std::filesystem::path output_path =
            std::filesystem::current_path() / "p620_coordination_contour_example.geojson";
        std::ofstream output_stream(output_path, std::ios::binary);
        if (!output_stream) {
            throw std::runtime_error("Failed to open GeoJSON output file.");
        }
        output_stream << geojson;
        output_stream.close();

        std::cout << "GeoJSON written to: " << output_path.string() << '\n';
        std::cout << "GeoJSON preview:\n";
        std::cout << geojson.substr(0U, std::min<std::size_t>(geojson.size(), 240U)) << "...\n";

        return 0;
    } catch (const std::exception& exception) {
        std::cerr << "Example execution failed: " << exception.what() << '\n';
        return 1;
    }
}
