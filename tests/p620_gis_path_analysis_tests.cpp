#include "p620_gis_path_analysis.h"

#include <cmath>
#include <memory>

#include <gtest/gtest.h>

namespace {

using p620::AzimuthDeg;
using p620::CoastDistanceStatus;
using p620::DistanceKm;
using p620::FunctionElevationProvider;
using p620::FunctionSurfaceClassifier;
using p620::GeoCoordinateDeg;
using p620::GisPathAnalysisOptions;
using p620::GisPathAnalyzer;
using p620::GreatCirclePathRequest;
using p620::HeightKm;
using p620::LatitudeDeg;
using p620::LongitudeDeg;
using p620::SurfaceClass;

constexpr double kTolerance = 1.0e-6;

TEST(P620GisPathAnalysisTest, GreatCircleSamplingReachesExpectedEndpoint) {
    const auto elevation_provider = std::make_shared<FunctionElevationProvider>(
        [](const GeoCoordinateDeg&) { return HeightKm{0.0}; });
    const auto surface_classifier = std::make_shared<FunctionSurfaceClassifier>(
        [](const GeoCoordinateDeg&) { return SurfaceClass::Land; });

    const GisPathAnalyzer analyzer(elevation_provider, surface_classifier);

    const auto result = analyzer.analyze(
        GreatCirclePathRequest{
            .earth_station = GeoCoordinateDeg{
                .latitude = LatitudeDeg{0.0},
                .longitude = LongitudeDeg{0.0},
            },
            .azimuth = AzimuthDeg{90.0},
            .path_distance = DistanceKm{100.0},
        },
        GisPathAnalysisOptions{
            .sample_step = DistanceKm{25.0},
            .coastal_buffer_km = DistanceKm{0.0},
            .station_height_agl = HeightKm{0.0},
            .effective_earth_radius_km = DistanceKm{8500.0},
        });

    ASSERT_EQ(result.terrain_profile.points.size(), 5U);
    const auto& end_point = result.terrain_profile.points.back().coordinate;
    EXPECT_NEAR(end_point.latitude.value, 0.0, 1.0e-3);
    EXPECT_NEAR(end_point.longitude.value, 0.899, 1.0e-2);
}

TEST(P620GisPathAnalysisTest, LandSeaMetricsDistinguishDcDlmAndDtm) {
    const auto elevation_provider = std::make_shared<FunctionElevationProvider>(
        [](const GeoCoordinateDeg&) { return HeightKm{0.0}; });
    const auto surface_classifier = std::make_shared<FunctionSurfaceClassifier>(
        [](const GeoCoordinateDeg& coordinate) {
            if (coordinate.longitude.value < 0.20) {
                return SurfaceClass::Land;
            }
            if (coordinate.longitude.value < 0.40) {
                return SurfaceClass::Sea;
            }
            return SurfaceClass::Land;
        });

    const GisPathAnalyzer analyzer(elevation_provider, surface_classifier);
    const auto result = analyzer.analyze(
        GreatCirclePathRequest{
            .earth_station = GeoCoordinateDeg{
                .latitude = LatitudeDeg{0.0},
                .longitude = LongitudeDeg{0.0},
            },
            .azimuth = AzimuthDeg{90.0},
            .path_distance = DistanceKm{100.0},
        },
        GisPathAnalysisOptions{
            .sample_step = DistanceKm{10.0},
            .coastal_buffer_km = DistanceKm{15.0},
            .station_height_agl = HeightKm{0.0},
            .effective_earth_radius_km = DistanceKm{8500.0},
        });

    EXPECT_EQ(result.d_c_status, CoastDistanceStatus::CoastFound);
    EXPECT_NEAR(result.d_c.value, 25.0, kTolerance);
    EXPECT_NEAR(result.d_tm.value, 50.0, kTolerance);
    EXPECT_NEAR(result.d_lm.value, 30.0, kTolerance);
    EXPECT_GT(result.d_tm.value, result.d_lm.value);
}

TEST(P620GisPathAnalysisTest, TerrainShieldingDetectsPositiveHorizonAngle) {
    const auto elevation_provider = std::make_shared<FunctionElevationProvider>(
        [](const GeoCoordinateDeg& coordinate) {
            if (coordinate.longitude.value < 0.18) {
                return HeightKm{0.0};
            }
            if (coordinate.longitude.value < 0.27) {
                return HeightKm{0.4};
            }
            return HeightKm{0.0};
        });
    const auto surface_classifier = std::make_shared<FunctionSurfaceClassifier>(
        [](const GeoCoordinateDeg&) { return SurfaceClass::Land; });

    const GisPathAnalyzer analyzer(elevation_provider, surface_classifier);
    const auto result = analyzer.analyze(
        GreatCirclePathRequest{
            .earth_station = GeoCoordinateDeg{
                .latitude = LatitudeDeg{0.0},
                .longitude = LongitudeDeg{0.0},
            },
            .azimuth = AzimuthDeg{90.0},
            .path_distance = DistanceKm{50.0},
        },
        GisPathAnalysisOptions{
            .sample_step = DistanceKm{10.0},
            .coastal_buffer_km = DistanceKm{0.0},
            .station_height_agl = HeightKm{0.01},
            .effective_earth_radius_km = DistanceKm{8500.0},
        });

    EXPECT_TRUE(result.terrain_shielding.terrain_shielded);
    EXPECT_NEAR(result.terrain_shielding.horizon_distance.value, 30.0, kTolerance);
    EXPECT_GT(result.terrain_shielding.maximum_elevation_angle.value, 0.0);
}

TEST(P620GisPathAnalysisTest, NoCoastScenarioKeepsDcAtPathDistance) {
    const auto elevation_provider = std::make_shared<FunctionElevationProvider>(
        [](const GeoCoordinateDeg&) { return HeightKm{0.0}; });
    const auto surface_classifier = std::make_shared<FunctionSurfaceClassifier>(
        [](const GeoCoordinateDeg&) { return SurfaceClass::Land; });

    const GisPathAnalyzer analyzer(elevation_provider, surface_classifier);
    const auto result = analyzer.analyze(
        GreatCirclePathRequest{
            .earth_station = GeoCoordinateDeg{
                .latitude = LatitudeDeg{5.0},
                .longitude = LongitudeDeg{5.0},
            },
            .azimuth = AzimuthDeg{0.0},
            .path_distance = DistanceKm{80.0},
        },
        GisPathAnalysisOptions{});

    EXPECT_EQ(result.d_c_status, CoastDistanceStatus::NoCoastWithinPath);
    EXPECT_NEAR(result.d_c.value, 80.0, kTolerance);
}

}  // namespace
