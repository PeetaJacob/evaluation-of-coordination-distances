#include "p620_gis_path_analysis.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <string>

namespace p620 {
namespace {

constexpr double kDegreesPerHalfTurn = 180.0;
constexpr double kFullLongitudeSpanDeg = 360.0;
constexpr double kMeanEarthRadiusKm = 6371.0088;
constexpr double kMinimumPositive = 1.0e-12;
constexpr double kDistanceToleranceKm = 1.0e-12;

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::invalid_argument(message);
    }
}

double clamp_unit_interval(double value) {
    if (!std::isfinite(value)) {
        throw std::invalid_argument("Encountered a non-finite trigonometric argument.");
    }
    return std::clamp(value, -1.0, 1.0);
}

double clamp_positive(double value) {
    if (!std::isfinite(value)) {
        throw std::invalid_argument("Encountered a non-finite numeric value.");
    }
    return std::max(value, kMinimumPositive);
}

double to_radians(double degrees) {
    return degrees * std::numbers::pi_v<double> / kDegreesPerHalfTurn;
}

double to_degrees(double radians) {
    return radians * kDegreesPerHalfTurn / std::numbers::pi_v<double>;
}

double wrap_longitude_degrees(double longitude_degrees) {
    double wrapped = std::fmod(longitude_degrees + kDegreesPerHalfTurn, kFullLongitudeSpanDeg);
    if (wrapped < 0.0) {
        wrapped += kFullLongitudeSpanDeg;
    }
    return wrapped - kDegreesPerHalfTurn;
}

HeightKm make_height(double value) {
    return HeightKm{value};
}

DistanceKm make_distance(double value) {
    return DistanceKm{value};
}

AngleDeg make_angle_deg(double value) {
    return AngleDeg{value};
}

bool is_land_surface(SurfaceClass surface_class) {
    return surface_class == SurfaceClass::Land;
}

void validate_coordinate(const GeoCoordinateDeg& coordinate) {
    require(
        coordinate.latitude.value >= -90.0 && coordinate.latitude.value <= 90.0,
        "Latitude must be in the range [-90, 90] degrees.");
    require(
        coordinate.longitude.value >= -180.0 && coordinate.longitude.value <= 180.0,
        "Longitude must be in the range [-180, 180] degrees.");
}

void validate_request(const GreatCirclePathRequest& request) {
    validate_coordinate(request.earth_station);
    require(std::isfinite(request.azimuth.value), "Azimuth must be finite.");
    require(request.path_distance.value > 0.0, "Path distance must be positive.");
}

void validate_options(const GisPathAnalysisOptions& options) {
    require(options.sample_step.value > 0.0, "Sample step must be positive.");
    require(options.coastal_buffer_km.value >= 0.0, "Coastal buffer must be non-negative.");
    require(std::isfinite(options.station_height_agl.value), "Station height AGL must be finite.");
    require(
        options.effective_earth_radius_km.value > 0.0,
        "Effective Earth radius must be positive.");
}

GeoCoordinateDeg great_circle_point(
    const GeoCoordinateDeg& start,
    AzimuthDeg azimuth,
    DistanceKm distance_from_start) {
    const double latitude_1 = to_radians(start.latitude.value);
    const double longitude_1 = to_radians(start.longitude.value);
    const double bearing = to_radians(azimuth.value);
    const double angular_distance = distance_from_start.value / kMeanEarthRadiusKm;

    const double sin_latitude_1 = std::sin(latitude_1);
    const double cos_latitude_1 = std::cos(latitude_1);
    const double sin_angular_distance = std::sin(angular_distance);
    const double cos_angular_distance = std::cos(angular_distance);

    const double latitude_2 = std::asin(
        clamp_unit_interval(
            sin_latitude_1 * cos_angular_distance +
            cos_latitude_1 * sin_angular_distance * std::cos(bearing)));

    const double longitude_2 =
        longitude_1 +
        std::atan2(
            std::sin(bearing) * sin_angular_distance * cos_latitude_1,
            cos_angular_distance - sin_latitude_1 * std::sin(latitude_2));

    return GeoCoordinateDeg{
        .latitude = LatitudeDeg{to_degrees(latitude_2)},
        .longitude = LongitudeDeg{wrap_longitude_degrees(to_degrees(longitude_2))},
    };
}

std::vector<double> coastline_crossings_km(const TerrainProfile& terrain_profile) {
    std::vector<double> crossings_km;
    if (terrain_profile.points.size() < 2U) {
        return crossings_km;
    }

    for (std::size_t i = 1; i < terrain_profile.points.size(); ++i) {
        const TerrainProfilePoint& previous = terrain_profile.points[i - 1U];
        const TerrainProfilePoint& current = terrain_profile.points[i];
        if (previous.surface_class != current.surface_class) {
            crossings_km.push_back(
                0.5 * (previous.distance_from_station.value + current.distance_from_station.value));
        }
    }

    return crossings_km;
}

double longest_run_km(
    const TerrainProfile& terrain_profile,
    const std::function<bool(const TerrainProfilePoint&)>& predicate) {
    double longest_run_km_value = 0.0;
    double current_run_start_km = 0.0;
    bool current_run_active = false;

    for (std::size_t i = 0; i < terrain_profile.points.size(); ++i) {
        const TerrainProfilePoint& point = terrain_profile.points[i];
        const bool matches = predicate(point);

        if (matches && !current_run_active) {
            current_run_active = true;
            current_run_start_km = point.distance_from_station.value;
        }

        const bool closes_run =
            current_run_active &&
            (!matches || i + 1U == terrain_profile.points.size());
        if (closes_run) {
            const double current_end_km =
                matches ? point.distance_from_station.value
                        : terrain_profile.points[i - 1U].distance_from_station.value;
            longest_run_km_value =
                std::max(longest_run_km_value, current_end_km - current_run_start_km);
            current_run_active = false;
        }
    }

    return longest_run_km_value;
}

}  // namespace

std::vector<GreatCirclePathSample> GreatCircleSampler::sample(
    const GreatCirclePathRequest& request,
    DistanceKm sample_step) const {
    validate_request(request);
    require(sample_step.value > 0.0, "Sample step must be positive.");

    std::vector<GreatCirclePathSample> samples;
    const std::size_t whole_steps =
        static_cast<std::size_t>(std::floor(request.path_distance.value / sample_step.value));

    samples.reserve(whole_steps + 2U);
    for (std::size_t i = 0; i <= whole_steps; ++i) {
        const double distance_km = std::min(
            request.path_distance.value,
            static_cast<double>(i) * sample_step.value);
        samples.push_back(
            GreatCirclePathSample{
                .index = i,
                .distance_from_station = make_distance(distance_km),
                .coordinate = great_circle_point(
                    request.earth_station,
                    request.azimuth,
                    make_distance(distance_km)),
            });
    }

    const double final_distance_km = samples.back().distance_from_station.value;
    if (std::abs(final_distance_km - request.path_distance.value) > kDistanceToleranceKm) {
        samples.push_back(
            GreatCirclePathSample{
                .index = samples.size(),
                .distance_from_station = request.path_distance,
                .coordinate = great_circle_point(
                    request.earth_station,
                    request.azimuth,
                    request.path_distance),
            });
    }

    return samples;
}

TerrainProfile TerrainProfileBuilder::build(
    const std::vector<GreatCirclePathSample>& path_samples,
    const ElevationProvider& elevation_provider,
    const SurfaceClassifier& surface_classifier,
    const GisPathAnalysisOptions& options) const {
    validate_options(options);
    require(!path_samples.empty(), "At least one path sample is required.");

    TerrainProfile terrain_profile{};
    terrain_profile.points.reserve(path_samples.size());

    for (const GreatCirclePathSample& path_sample : path_samples) {
        const HeightKm terrain_height = elevation_provider.terrain_height_amsl(path_sample.coordinate);
        const SurfaceClass surface_class = surface_classifier.classify(path_sample.coordinate);

        terrain_profile.points.push_back(
            TerrainProfilePoint{
                .index = path_sample.index,
                .distance_from_station = path_sample.distance_from_station,
                .coordinate = path_sample.coordinate,
                .terrain_height_amsl = terrain_height,
                .surface_class = surface_class,
                .inland = false,
                .curvature_adjusted_height = terrain_height,
                .apparent_elevation_angle = AngleDeg{0.0},
            });
    }

    const std::vector<double> crossings_km = coastline_crossings_km(terrain_profile);
    for (TerrainProfilePoint& point : terrain_profile.points) {
        if (!is_land_surface(point.surface_class)) {
            point.inland = false;
            continue;
        }

        double minimum_crossing_distance_km = std::numeric_limits<double>::infinity();
        for (const double crossing_km : crossings_km) {
            minimum_crossing_distance_km =
                std::min(minimum_crossing_distance_km, std::abs(point.distance_from_station.value - crossing_km));
        }

        point.inland =
            minimum_crossing_distance_km > options.coastal_buffer_km.value ||
            !std::isfinite(minimum_crossing_distance_km);
    }

    if (!terrain_profile.points.empty()) {
        std::size_t section_start_index = 0U;
        for (std::size_t i = 1; i <= terrain_profile.points.size(); ++i) {
            const bool section_boundary =
                i == terrain_profile.points.size() ||
                terrain_profile.points[i].surface_class != terrain_profile.points[section_start_index].surface_class ||
                terrain_profile.points[i].inland != terrain_profile.points[section_start_index].inland;

            if (section_boundary) {
                terrain_profile.sections.push_back(
                    PathSection{
                        .surface_class = terrain_profile.points[section_start_index].surface_class,
                        .start_distance = terrain_profile.points[section_start_index].distance_from_station,
                        .end_distance = terrain_profile.points[i - 1U].distance_from_station,
                        .inland = terrain_profile.points[section_start_index].inland,
                    });
                section_start_index = i;
            }
        }
    }

    const double station_reference_height_km =
        terrain_profile.points.front().terrain_height_amsl.value + options.station_height_agl.value;

    for (TerrainProfilePoint& point : terrain_profile.points) {
        const double distance_km = point.distance_from_station.value;
        const double curvature_drop_km =
            distance_km <= 0.0
                ? 0.0
                : (std::pow(distance_km, 2.0) /
                   (2.0 * clamp_positive(options.effective_earth_radius_km.value)));
        const double curvature_adjusted_height_km =
            point.terrain_height_amsl.value - curvature_drop_km;
        point.curvature_adjusted_height = make_height(curvature_adjusted_height_km);

        if (distance_km <= 0.0) {
            point.apparent_elevation_angle = make_angle_deg(0.0);
            continue;
        }

        const double apparent_height_difference_km =
            curvature_adjusted_height_km - station_reference_height_km;
        point.apparent_elevation_angle = make_angle_deg(
            to_degrees(std::atan2(apparent_height_difference_km, distance_km)));
    }

    return terrain_profile;
}

DistanceKm PathMetricCalculator::calculate_d_c(const TerrainProfile& terrain_profile) const {
    require(!terrain_profile.points.empty(), "Terrain profile must not be empty.");
    const TerrainProfilePoint& first_point = terrain_profile.points.front();

    if (first_point.surface_class == SurfaceClass::Sea) {
        return make_distance(0.0);
    }

    const std::vector<double> crossings_km = coastline_crossings_km(terrain_profile);
    if (crossings_km.empty()) {
        return terrain_profile.points.back().distance_from_station;
    }

    return make_distance(crossings_km.front());
}

CoastDistanceStatus PathMetricCalculator::calculate_d_c_status(
    const TerrainProfile& terrain_profile) const {
    require(!terrain_profile.points.empty(), "Terrain profile must not be empty.");
    const TerrainProfilePoint& first_point = terrain_profile.points.front();

    if (first_point.surface_class == SurfaceClass::Sea) {
        return CoastDistanceStatus::StartsOverSea;
    }

    return coastline_crossings_km(terrain_profile).empty()
               ? CoastDistanceStatus::NoCoastWithinPath
               : CoastDistanceStatus::CoastFound;
}

DistanceKm PathMetricCalculator::calculate_d_lm(const TerrainProfile& terrain_profile) const {
    return make_distance(
        longest_run_km(
            terrain_profile,
            [](const TerrainProfilePoint& point) { return point.inland; }));
}

DistanceKm PathMetricCalculator::calculate_d_tm(const TerrainProfile& terrain_profile) const {
    return make_distance(
        longest_run_km(
            terrain_profile,
            [](const TerrainProfilePoint& point) { return is_land_surface(point.surface_class); }));
}

TerrainShieldingResult PathMetricCalculator::calculate_terrain_shielding(
    const TerrainProfile& terrain_profile,
    const GisPathAnalysisOptions& options) const {
    validate_options(options);
    require(!terrain_profile.points.empty(), "Terrain profile must not be empty.");

    TerrainShieldingResult result{};
    result.maximum_elevation_angle = make_angle_deg(-90.0);
    result.horizon_distance = make_distance(0.0);
    result.horizon_terrain_height_amsl = terrain_profile.points.front().terrain_height_amsl;

    for (std::size_t i = 1; i < terrain_profile.points.size(); ++i) {
        const TerrainProfilePoint& point = terrain_profile.points[i];
        if (point.apparent_elevation_angle.value > result.maximum_elevation_angle.value) {
            result.maximum_elevation_angle = point.apparent_elevation_angle;
            result.horizon_distance = point.distance_from_station;
            result.horizon_terrain_height_amsl = point.terrain_height_amsl;
        }
    }

    result.terrain_shielded = result.maximum_elevation_angle.value > 0.0;
    return result;
}

GisPathAnalyzer::GisPathAnalyzer(
    std::shared_ptr<const ElevationProvider> elevation_provider,
    std::shared_ptr<const SurfaceClassifier> surface_classifier,
    GreatCircleSampler sampler,
    TerrainProfileBuilder terrain_profile_builder,
    PathMetricCalculator metric_calculator)
    : elevation_provider_(std::move(elevation_provider)),
      surface_classifier_(std::move(surface_classifier)),
      sampler_(std::move(sampler)),
      terrain_profile_builder_(std::move(terrain_profile_builder)),
      metric_calculator_(std::move(metric_calculator)) {
    require(elevation_provider_ != nullptr, "Elevation provider must not be null.");
    require(surface_classifier_ != nullptr, "Surface classifier must not be null.");
}

GisPathAnalysisResult GisPathAnalyzer::analyze(
    const GreatCirclePathRequest& request,
    const GisPathAnalysisOptions& options) const {
    validate_request(request);
    validate_options(options);

    const std::vector<GreatCirclePathSample> path_samples =
        sampler_.sample(request, options.sample_step);
    const TerrainProfile terrain_profile = terrain_profile_builder_.build(
        path_samples,
        *elevation_provider_,
        *surface_classifier_,
        options);

    GisPathAnalysisResult result{};
    result.request = request;
    result.options = options;
    result.terrain_profile = terrain_profile;
    result.d_c = metric_calculator_.calculate_d_c(result.terrain_profile);
    result.d_c_status = metric_calculator_.calculate_d_c_status(result.terrain_profile);
    result.d_lm = metric_calculator_.calculate_d_lm(result.terrain_profile);
    result.d_tm = metric_calculator_.calculate_d_tm(result.terrain_profile);
    result.terrain_shielding =
        metric_calculator_.calculate_terrain_shielding(result.terrain_profile, options);
    return result;
}

FunctionElevationProvider::FunctionElevationProvider(FunctionType function)
    : function_(std::move(function)) {
    require(static_cast<bool>(function_), "Elevation function must not be empty.");
}

HeightKm FunctionElevationProvider::terrain_height_amsl(const GeoCoordinateDeg& coordinate) const {
    validate_coordinate(coordinate);
    return function_(coordinate);
}

FunctionSurfaceClassifier::FunctionSurfaceClassifier(FunctionType function)
    : function_(std::move(function)) {
    require(static_cast<bool>(function_), "Surface classifier function must not be empty.");
}

SurfaceClass FunctionSurfaceClassifier::classify(const GeoCoordinateDeg& coordinate) const {
    validate_coordinate(coordinate);
    return function_(coordinate);
}

}  // namespace p620
