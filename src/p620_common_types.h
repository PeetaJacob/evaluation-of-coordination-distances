#pragma once

namespace p620 {

struct FrequencyGHz final {
    double value{};
};

struct DistanceKm final {
    double value{};
};

struct HeightKm final {
    double value{};
};

struct AngleDeg final {
    double value{};
};

struct LatitudeDeg final {
    double value{};
};

struct LongitudeDeg final {
    double value{};
};

struct AzimuthDeg final {
    double value{};
};

struct GeoCoordinateDeg final {
    LatitudeDeg latitude{};
    LongitudeDeg longitude{};
};

struct AngleRad final {
    double value{};
};

struct TimePercentage final {
    double value{};
};

struct Refractivity final {
    double value{};
};

struct WaterVapourDensityGm3 final {
    double value{};
};

struct SpecificAttenuationDbPerKm final {
    double value{};
};

struct LossDb final {
    double value{};
};

struct GainDb final {
    double value{};
};

struct RainRateMmPerHour final {
    double value{};
};

struct Dimensionless final {
    double value{};
};

}  // namespace p620
