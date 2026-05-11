#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "p620_gis_path_analysis.h"

namespace p620 {

struct CoordinationDistanceContext final {
    AzimuthDeg azimuth{};
    GreatCirclePathRequest path_request{};
    GisPathAnalysisResult path_analysis{};
};

class CoordinationDistanceEvaluator {
public:
    virtual ~CoordinationDistanceEvaluator() = default;

    virtual DistanceKm coordination_distance(const CoordinationDistanceContext& context) const = 0;
};

class FunctionCoordinationDistanceEvaluator final : public CoordinationDistanceEvaluator {
public:
    using FunctionType = std::function<DistanceKm(const CoordinationDistanceContext&)>;

    explicit FunctionCoordinationDistanceEvaluator(FunctionType function);

    DistanceKm coordination_distance(const CoordinationDistanceContext& context) const override;

private:
    FunctionType function_;
};

struct CoordinationContourRequest final {
    GeoCoordinateDeg earth_station{};
    DistanceKm analysis_distance{};
    GisPathAnalysisOptions gis_options{};
};

struct CoordinationContourSample final {
    AzimuthDeg azimuth{};
    DistanceKm d_mode_1{};
    DistanceKm d_mode_2{};
    DistanceKm d_coordination{};
    GeoCoordinateDeg boundary_point{};
    double unwrapped_longitude_degrees{};
};

struct CoordinationContourPolygon final {
    std::vector<GeoCoordinateDeg> exterior_ring{};
    bool crosses_antimeridian{};
};

struct CoordinationContourResult final {
    CoordinationContourRequest request{};
    std::vector<CoordinationContourSample> samples{};
    CoordinationContourPolygon polygon{};
};

class CoordinationContourGenerator final {
public:
    CoordinationContourGenerator(
        std::shared_ptr<const GisPathAnalyzer> gis_path_analyzer,
        std::shared_ptr<const CoordinationDistanceEvaluator> mode_1_evaluator,
        std::shared_ptr<const CoordinationDistanceEvaluator> mode_2_evaluator);

    CoordinationContourResult generate(const CoordinationContourRequest& request) const;

private:
    std::shared_ptr<const GisPathAnalyzer> gis_path_analyzer_;
    std::shared_ptr<const CoordinationDistanceEvaluator> mode_1_evaluator_;
    std::shared_ptr<const CoordinationDistanceEvaluator> mode_2_evaluator_;
};

class CoordinationPolygonBuilder final {
public:
    CoordinationContourPolygon build(
        const GeoCoordinateDeg& earth_station,
        const std::vector<CoordinationContourSample>& samples) const;
};

class CoordinationGeoJsonExporter final {
public:
    std::string export_feature_collection(const CoordinationContourResult& contour_result) const;

private:
    std::string export_polygon_geometry(const CoordinationContourPolygon& polygon) const;
};

}  // namespace p620
