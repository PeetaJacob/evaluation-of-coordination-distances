#include "p620_coordination_contour.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <numbers>
#include <sstream>
#include <stdexcept>
#include <string>

namespace p620 {
namespace {

constexpr int kMinimumAzimuthDegrees = 0;
constexpr int kMaximumAzimuthDegrees = 359;
constexpr double kDegreesPerHalfTurn = 180.0;
constexpr double kFullLongitudeSpanDeg = 360.0;
constexpr double kMeanEarthRadiusKm = 6371.0088;
constexpr double kMinimumPositive = 1.0e-12;
constexpr double kLongitudeContinuityThresholdDeg = 180.0;
constexpr int kGeoJsonPrecisionDigits = 12;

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

void validate_coordinate(const GeoCoordinateDeg& coordinate) {
    require(
        coordinate.latitude.value >= -90.0 && coordinate.latitude.value <= 90.0,
        "Latitude must be in the range [-90, 90] degrees.");
    require(
        coordinate.longitude.value >= -180.0 && coordinate.longitude.value <= 180.0,
        "Longitude must be in the range [-180, 180] degrees.");
}

void validate_request(const CoordinationContourRequest& request) {
    validate_coordinate(request.earth_station);
    require(request.analysis_distance.value > 0.0, "analysis_distance must be positive.");
    require(request.gis_options.sample_step.value > 0.0, "GIS sample step must be positive.");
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

double unwrap_longitude_degrees(double previous_unwrapped, double current_wrapped) {
    double candidate = current_wrapped;
    while (candidate - previous_unwrapped > kLongitudeContinuityThresholdDeg) {
        candidate -= kFullLongitudeSpanDeg;
    }
    while (previous_unwrapped - candidate > kLongitudeContinuityThresholdDeg) {
        candidate += kFullLongitudeSpanDeg;
    }
    return candidate;
}

std::string format_number(double value) {
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(kGeoJsonPrecisionDigits) << value;
    return stream.str();
}

std::string coordinate_to_geojson(const GeoCoordinateDeg& coordinate) {
    return "[" + format_number(coordinate.longitude.value) + "," +
           format_number(coordinate.latitude.value) + "]";
}

}  // namespace

FunctionCoordinationDistanceEvaluator::FunctionCoordinationDistanceEvaluator(FunctionType function)
    : function_(std::move(function)) {
    require(static_cast<bool>(function_), "Coordination distance evaluator function must not be empty.");
}

DistanceKm FunctionCoordinationDistanceEvaluator::coordination_distance(
    const CoordinationDistanceContext& context) const {
    return function_(context);
}

CoordinationContourGenerator::CoordinationContourGenerator(
    std::shared_ptr<const GisPathAnalyzer> gis_path_analyzer,
    std::shared_ptr<const CoordinationDistanceEvaluator> mode_1_evaluator,
    std::shared_ptr<const CoordinationDistanceEvaluator> mode_2_evaluator)
    : gis_path_analyzer_(std::move(gis_path_analyzer)),
      mode_1_evaluator_(std::move(mode_1_evaluator)),
      mode_2_evaluator_(std::move(mode_2_evaluator)) {
    require(gis_path_analyzer_ != nullptr, "GIS path analyzer must not be null.");
    require(mode_1_evaluator_ != nullptr, "Mode (1) evaluator must not be null.");
    require(mode_2_evaluator_ != nullptr, "Mode (2) evaluator must not be null.");
}

CoordinationContourResult CoordinationContourGenerator::generate(
    const CoordinationContourRequest& request) const {
    validate_request(request);

    CoordinationContourResult result{};
    result.request = request;
    result.samples.reserve(static_cast<std::size_t>(kMaximumAzimuthDegrees - kMinimumAzimuthDegrees + 1));

    double previous_unwrapped_longitude_degrees = request.earth_station.longitude.value;

    for (int azimuth_degrees = kMinimumAzimuthDegrees;
         azimuth_degrees <= kMaximumAzimuthDegrees;
         ++azimuth_degrees) {
        const AzimuthDeg azimuth{static_cast<double>(azimuth_degrees)};
        const GreatCirclePathRequest path_request{
            .earth_station = request.earth_station,
            .azimuth = azimuth,
            .path_distance = request.analysis_distance,
        };
        const GisPathAnalysisResult path_analysis =
            gis_path_analyzer_->analyze(path_request, request.gis_options);
        const CoordinationDistanceContext context{
            .azimuth = azimuth,
            .path_request = path_request,
            .path_analysis = path_analysis,
        };

        const DistanceKm d_mode_1 = mode_1_evaluator_->coordination_distance(context);
        const DistanceKm d_mode_2 = mode_2_evaluator_->coordination_distance(context);
        const DistanceKm d_coordination{std::max(d_mode_1.value, d_mode_2.value)};
        require(
            d_coordination.value >= 0.0 && d_coordination.value <= request.analysis_distance.value,
            "The coordination distance must be in the range [0, analysis_distance].");

        const GeoCoordinateDeg boundary_point =
            great_circle_point(request.earth_station, azimuth, d_coordination);
        const double unwrapped_longitude_degrees =
            result.samples.empty()
                ? boundary_point.longitude.value
                : unwrap_longitude_degrees(previous_unwrapped_longitude_degrees, boundary_point.longitude.value);
        previous_unwrapped_longitude_degrees = unwrapped_longitude_degrees;

        result.samples.push_back(
            CoordinationContourSample{
                .azimuth = azimuth,
                .d_mode_1 = d_mode_1,
                .d_mode_2 = d_mode_2,
                .d_coordination = d_coordination,
                .boundary_point = boundary_point,
                .unwrapped_longitude_degrees = unwrapped_longitude_degrees,
            });
    }

    CoordinationPolygonBuilder polygon_builder;
    result.polygon = polygon_builder.build(request.earth_station, result.samples);
    return result;
}

CoordinationContourPolygon CoordinationPolygonBuilder::build(
    const GeoCoordinateDeg& earth_station,
    const std::vector<CoordinationContourSample>& samples) const {
    validate_coordinate(earth_station);
    require(samples.size() == 360U, "A complete 0 degree to 359 degree sample set is required.");

    CoordinationContourPolygon polygon{};
    polygon.exterior_ring.reserve(samples.size() + 1U);

    double minimum_unwrapped_longitude_degrees = samples.front().unwrapped_longitude_degrees;
    double maximum_unwrapped_longitude_degrees = samples.front().unwrapped_longitude_degrees;

    for (const CoordinationContourSample& sample : samples) {
        minimum_unwrapped_longitude_degrees =
            std::min(minimum_unwrapped_longitude_degrees, sample.unwrapped_longitude_degrees);
        maximum_unwrapped_longitude_degrees =
            std::max(maximum_unwrapped_longitude_degrees, sample.unwrapped_longitude_degrees);

        polygon.exterior_ring.push_back(
            GeoCoordinateDeg{
                .latitude = sample.boundary_point.latitude,
                .longitude = LongitudeDeg{sample.unwrapped_longitude_degrees},
            });
    }

    polygon.exterior_ring.push_back(polygon.exterior_ring.front());
    polygon.crosses_antimeridian =
        (maximum_unwrapped_longitude_degrees - minimum_unwrapped_longitude_degrees) >
        kLongitudeContinuityThresholdDeg;

    return polygon;
}

std::string CoordinationGeoJsonExporter::export_feature_collection(
    const CoordinationContourResult& contour_result) const {
    require(
        !contour_result.samples.empty(),
        "Contour result must contain samples before GeoJSON export.");
    require(
        !contour_result.polygon.exterior_ring.empty(),
        "Contour polygon must not be empty before GeoJSON export.");

    std::ostringstream stream;
    stream << "{";
    stream << "\"type\":\"FeatureCollection\",";
    stream << "\"features\":[";
    stream << "{";
    stream << "\"type\":\"Feature\",";
    stream << "\"properties\":{";
    stream << "\"crs\":\"WGS84\",";
    stream << "\"earth_station_longitude\":" << format_number(contour_result.request.earth_station.longitude.value) << ",";
    stream << "\"earth_station_latitude\":" << format_number(contour_result.request.earth_station.latitude.value) << ",";
    stream << "\"analysis_distance_km\":" << format_number(contour_result.request.analysis_distance.value) << ",";
    stream << "\"crosses_antimeridian\":" << (contour_result.polygon.crosses_antimeridian ? "true" : "false");
    stream << "},";
    stream << "\"geometry\":";
    stream << export_polygon_geometry(contour_result.polygon);
    stream << "}";
    stream << "]";
    stream << "}";
    return stream.str();
}

std::string CoordinationGeoJsonExporter::export_polygon_geometry(
    const CoordinationContourPolygon& polygon) const {
    require(!polygon.exterior_ring.empty(), "Polygon ring must not be empty.");

    std::ostringstream stream;
    stream << "{";
    stream << "\"type\":\"Polygon\",";
    stream << "\"coordinates\":[[";
    for (std::size_t i = 0; i < polygon.exterior_ring.size(); ++i) {
        if (i > 0U) {
            stream << ",";
        }
        stream << coordinate_to_geojson(polygon.exterior_ring[i]);
    }
    stream << "]]";
    stream << "}";
    return stream.str();
}

}  // namespace p620
