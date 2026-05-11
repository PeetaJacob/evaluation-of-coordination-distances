#include "p620_coordination_contour.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

#include <gtest/gtest.h>

namespace {

using p620::CoordinationContourGenerator;
using p620::CoordinationContourRequest;
using p620::CoordinationGeoJsonExporter;
using p620::DistanceKm;
using p620::FunctionCoordinationDistanceEvaluator;
using p620::FunctionElevationProvider;
using p620::FunctionSurfaceClassifier;
using p620::GeoCoordinateDeg;
using p620::GisPathAnalysisOptions;
using p620::GisPathAnalyzer;
using p620::HeightKm;
using p620::LatitudeDeg;
using p620::LongitudeDeg;
using p620::SurfaceClass;

constexpr double kTolerance = 1.0e-9;

std::shared_ptr<const GisPathAnalyzer> make_gis_analyzer() {
    const auto elevation_provider = std::make_shared<FunctionElevationProvider>(
        [](const GeoCoordinateDeg&) { return HeightKm{0.0}; });
    const auto surface_classifier = std::make_shared<FunctionSurfaceClassifier>(
        [](const GeoCoordinateDeg&) { return SurfaceClass::Land; });
    return std::make_shared<GisPathAnalyzer>(elevation_provider, surface_classifier);
}

TEST(P620CoordinationContourTest, GeneratorSelectsMaximumOfMode1AndMode2) {
    const auto gis_analyzer = make_gis_analyzer();
    const auto mode_1_evaluator = std::make_shared<FunctionCoordinationDistanceEvaluator>(
        [](const p620::CoordinationDistanceContext& context) {
            return DistanceKm{50.0 + 0.1 * context.azimuth.value};
        });
    const auto mode_2_evaluator = std::make_shared<FunctionCoordinationDistanceEvaluator>(
        [](const p620::CoordinationDistanceContext& context) {
            return DistanceKm{40.0 + 0.2 * context.azimuth.value};
        });

    const CoordinationContourGenerator generator(gis_analyzer, mode_1_evaluator, mode_2_evaluator);
    const auto result = generator.generate(
        CoordinationContourRequest{
            .earth_station = GeoCoordinateDeg{
                .latitude = LatitudeDeg{10.0},
                .longitude = LongitudeDeg{20.0},
            },
            .analysis_distance = DistanceKm{200.0},
            .gis_options = GisPathAnalysisOptions{
                .sample_step = DistanceKm{10.0},
                .coastal_buffer_km = DistanceKm{0.0},
                .station_height_agl = HeightKm{0.0},
                .effective_earth_radius_km = DistanceKm{8500.0},
            },
        });

    ASSERT_EQ(result.samples.size(), 360U);
    EXPECT_NEAR(result.samples.front().d_mode_1.value, 50.0, kTolerance);
    EXPECT_NEAR(result.samples.front().d_mode_2.value, 40.0, kTolerance);
    EXPECT_NEAR(result.samples.front().d_coordination.value, 50.0, kTolerance);
    EXPECT_NEAR(result.samples.back().azimuth.value, 359.0, kTolerance);
    EXPECT_DOUBLE_EQ(
        result.samples.back().d_coordination.value,
        result.samples.back().d_mode_2.value);
}

TEST(P620CoordinationContourTest, PolygonBuilderClosesRingAndPreservesContinuity) {
    const auto gis_analyzer = make_gis_analyzer();
    const auto fixed_distance_evaluator = std::make_shared<FunctionCoordinationDistanceEvaluator>(
        [](const p620::CoordinationDistanceContext&) { return DistanceKm{120.0}; });

    const CoordinationContourGenerator generator(
        gis_analyzer,
        fixed_distance_evaluator,
        fixed_distance_evaluator);
    const auto result = generator.generate(
        CoordinationContourRequest{
            .earth_station = GeoCoordinateDeg{
                .latitude = LatitudeDeg{0.0},
                .longitude = LongitudeDeg{179.5},
            },
            .analysis_distance = DistanceKm{150.0},
            .gis_options = GisPathAnalysisOptions{
                .sample_step = DistanceKm{10.0},
                .coastal_buffer_km = DistanceKm{0.0},
                .station_height_agl = HeightKm{0.0},
                .effective_earth_radius_km = DistanceKm{8500.0},
            },
        });

    ASSERT_EQ(result.polygon.exterior_ring.size(), 361U);
    EXPECT_NEAR(
        result.polygon.exterior_ring.front().latitude.value,
        result.polygon.exterior_ring.back().latitude.value,
        kTolerance);
    EXPECT_NEAR(
        result.polygon.exterior_ring.front().longitude.value,
        result.polygon.exterior_ring.back().longitude.value,
        kTolerance);

    double maximum_step_deg = 0.0;
    for (std::size_t i = 1; i < result.polygon.exterior_ring.size(); ++i) {
        maximum_step_deg = std::max(
            maximum_step_deg,
            std::abs(
                result.polygon.exterior_ring[i].longitude.value -
                result.polygon.exterior_ring[i - 1U].longitude.value));
    }
    EXPECT_LT(maximum_step_deg, 180.0);
}

TEST(P620CoordinationContourTest, GeoJsonExporterProducesQgisCompatiblePolygonFeature) {
    const auto gis_analyzer = make_gis_analyzer();
    const auto fixed_distance_evaluator = std::make_shared<FunctionCoordinationDistanceEvaluator>(
        [](const p620::CoordinationDistanceContext&) { return DistanceKm{60.0}; });

    const CoordinationContourGenerator generator(
        gis_analyzer,
        fixed_distance_evaluator,
        fixed_distance_evaluator);
    const auto result = generator.generate(
        CoordinationContourRequest{
            .earth_station = GeoCoordinateDeg{
                .latitude = LatitudeDeg{35.0},
                .longitude = LongitudeDeg{-120.0},
            },
            .analysis_distance = DistanceKm{100.0},
            .gis_options = GisPathAnalysisOptions{
                .sample_step = DistanceKm{10.0},
                .coastal_buffer_km = DistanceKm{0.0},
                .station_height_agl = HeightKm{0.0},
                .effective_earth_radius_km = DistanceKm{8500.0},
            },
        });

    const CoordinationGeoJsonExporter exporter;
    const std::string geojson = exporter.export_feature_collection(result);

    EXPECT_NE(geojson.find("\"type\":\"FeatureCollection\""), std::string::npos);
    EXPECT_NE(geojson.find("\"type\":\"Feature\""), std::string::npos);
    EXPECT_NE(geojson.find("\"type\":\"Polygon\""), std::string::npos);
    EXPECT_NE(geojson.find("\"crs\":\"WGS84\""), std::string::npos);
    EXPECT_NE(
        geojson.find("\"earth_station_longitude\":-120.000000000000"),
        std::string::npos);
}

}  // namespace
