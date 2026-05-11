#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <vector>

#include "p620_common_types.h"

namespace p620 {

enum class SurfaceClass {
    Land,
    Sea,
    Unknown,
};

enum class CoastDistanceStatus {
    CoastFound,
    StartsOverSea,
    NoCoastWithinPath,
};

struct GreatCirclePathRequest final {
    GeoCoordinateDeg earth_station{};
    AzimuthDeg azimuth{};
    DistanceKm path_distance{};
};

struct GisPathAnalysisOptions final {
    DistanceKm sample_step{1.0};
    DistanceKm coastal_buffer_km{0.0};
    HeightKm station_height_agl{0.0};
    DistanceKm effective_earth_radius_km{DistanceKm{8500.0}};
};

struct GreatCirclePathSample final {
    std::size_t index{};
    DistanceKm distance_from_station{};
    GeoCoordinateDeg coordinate{};
};

struct TerrainProfilePoint final {
    std::size_t index{};
    DistanceKm distance_from_station{};
    GeoCoordinateDeg coordinate{};
    HeightKm terrain_height_amsl{};
    SurfaceClass surface_class{};
    bool inland{};
    HeightKm curvature_adjusted_height{};
    AngleDeg apparent_elevation_angle{};
};

struct PathSection final {
    SurfaceClass surface_class{};
    DistanceKm start_distance{};
    DistanceKm end_distance{};
    bool inland{};
};

struct TerrainShieldingResult final {
    bool terrain_shielded{};
    AngleDeg maximum_elevation_angle{};
    DistanceKm horizon_distance{};
    HeightKm horizon_terrain_height_amsl{};
};

struct TerrainProfile final {
    std::vector<TerrainProfilePoint> points{};
    std::vector<PathSection> sections{};
};

struct GisPathAnalysisResult final {
    GreatCirclePathRequest request{};
    GisPathAnalysisOptions options{};
    TerrainProfile terrain_profile{};
    DistanceKm d_c{};
    CoastDistanceStatus d_c_status{};
    DistanceKm d_lm{};
    DistanceKm d_tm{};
    TerrainShieldingResult terrain_shielding{};
};

class ElevationProvider {
public:
    virtual ~ElevationProvider() = default;

    virtual HeightKm terrain_height_amsl(const GeoCoordinateDeg& coordinate) const = 0;
};

class SurfaceClassifier {
public:
    virtual ~SurfaceClassifier() = default;

    virtual SurfaceClass classify(const GeoCoordinateDeg& coordinate) const = 0;
};

class GreatCircleSampler final {
public:
    std::vector<GreatCirclePathSample> sample(
        const GreatCirclePathRequest& request,
        DistanceKm sample_step) const;
};

class TerrainProfileBuilder final {
public:
    TerrainProfile build(
        const std::vector<GreatCirclePathSample>& path_samples,
        const ElevationProvider& elevation_provider,
        const SurfaceClassifier& surface_classifier,
        const GisPathAnalysisOptions& options) const;
};

class PathMetricCalculator final {
public:
    DistanceKm calculate_d_c(const TerrainProfile& terrain_profile) const;

    CoastDistanceStatus calculate_d_c_status(const TerrainProfile& terrain_profile) const;

    DistanceKm calculate_d_lm(const TerrainProfile& terrain_profile) const;

    DistanceKm calculate_d_tm(const TerrainProfile& terrain_profile) const;

    TerrainShieldingResult calculate_terrain_shielding(
        const TerrainProfile& terrain_profile,
        const GisPathAnalysisOptions& options) const;
};

class GisPathAnalyzer final {
public:
    GisPathAnalyzer(
        std::shared_ptr<const ElevationProvider> elevation_provider,
        std::shared_ptr<const SurfaceClassifier> surface_classifier,
        GreatCircleSampler sampler = {},
        TerrainProfileBuilder terrain_profile_builder = {},
        PathMetricCalculator metric_calculator = {});

    GisPathAnalysisResult analyze(
        const GreatCirclePathRequest& request,
        const GisPathAnalysisOptions& options = {}) const;

private:
    std::shared_ptr<const ElevationProvider> elevation_provider_;
    std::shared_ptr<const SurfaceClassifier> surface_classifier_;
    GreatCircleSampler sampler_;
    TerrainProfileBuilder terrain_profile_builder_;
    PathMetricCalculator metric_calculator_;
};

class FunctionElevationProvider final : public ElevationProvider {
public:
    using FunctionType = std::function<HeightKm(const GeoCoordinateDeg&)>;

    explicit FunctionElevationProvider(FunctionType function);

    HeightKm terrain_height_amsl(const GeoCoordinateDeg& coordinate) const override;

private:
    FunctionType function_;
};

class FunctionSurfaceClassifier final : public SurfaceClassifier {
public:
    using FunctionType = std::function<SurfaceClass(const GeoCoordinateDeg&)>;

    explicit FunctionSurfaceClassifier(FunctionType function);

    SurfaceClass classify(const GeoCoordinateDeg& coordinate) const override;

private:
    FunctionType function_;
};

}  // namespace p620
