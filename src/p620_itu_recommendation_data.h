#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "p620_common_types.h"

namespace p620 {

enum class ItuRecommendationKind {
    P836,
    P837,
    P838,
    P839,
};

enum class GridInterpolationMethod {
    NearestNeighbor,
    Bilinear,
    Bicubic,
};

enum class GridAxisWrapMode {
    Clamp,
    Wrap,
};

enum class P836Quantity {
    SurfaceWaterVapourDensity,
    TotalColumnarWaterVapourContent,
};

enum class P837Quantity {
    RainfallRate,
};

enum class P838Quantity {
    CoefficientK,
    CoefficientAlpha,
};

enum class P839Quantity {
    RainHeight,
    ZeroDegreeIsothermHeight,
};

struct GeographicQuery final {
    GeoCoordinateDeg location{};
};

struct GridInterpolationOptions final {
    GridInterpolationMethod method{GridInterpolationMethod::Bilinear};
    bool allow_longitude_wrap{true};
};

struct GridAxis final {
    std::vector<double> coordinates{};
    GridAxisWrapMode wrap_mode{GridAxisWrapMode::Clamp};
};

struct GridFieldMetadata final {
    ItuRecommendationKind recommendation{};
    std::string field_name{};
    std::string unit{};
    std::string storage_backend{};
};

struct GridFieldCacheKey final {
    ItuRecommendationKind recommendation{};
    std::string field_name{};
    std::string dataset_variant{};

    bool operator==(const GridFieldCacheKey& other) const = default;
};

struct GridFieldQueryDescriptor final {
    GridFieldCacheKey cache_key{};
    GridInterpolationOptions interpolation{};
};

struct RecommendationScalarValue final {
    double value{};
    std::string unit{};
    GridFieldMetadata metadata{};
};

struct P836Query final {
    GeographicQuery geographic_query{};
    P836Quantity quantity{};
    GridInterpolationOptions interpolation{};
    std::string dataset_variant{};
};

struct P837Query final {
    GeographicQuery geographic_query{};
    P837Quantity quantity{};
    GridInterpolationOptions interpolation{};
    std::string dataset_variant{};
};

struct P838Query final {
    GeographicQuery geographic_query{};
    P838Quantity quantity{};
    FrequencyGHz f{};
    GridInterpolationOptions interpolation{};
    std::string dataset_variant{};
};

struct P839Query final {
    GeographicQuery geographic_query{};
    P839Quantity quantity{};
    GridInterpolationOptions interpolation{};
    std::string dataset_variant{};
};

class GriddedField2D {
public:
    virtual ~GriddedField2D() = default;

    virtual const GridAxis& latitude_axis() const = 0;

    virtual const GridAxis& longitude_axis() const = 0;

    virtual const GridFieldMetadata& metadata() const = 0;

    virtual double value_at(std::size_t latitude_index, std::size_t longitude_index) const = 0;
};

class GridFieldRepository {
public:
    virtual ~GridFieldRepository() = default;

    virtual std::shared_ptr<const GriddedField2D> load_field(
        const GridFieldCacheKey& cache_key) const = 0;
};

class GridInterpolator2D final {
public:
    double interpolate(
        const GriddedField2D& field,
        const GeographicQuery& geographic_query,
        const GridInterpolationOptions& options) const;
};

class GridFieldCache final {
public:
    using LoaderFunction =
        std::function<std::shared_ptr<const GriddedField2D>(const GridFieldCacheKey&)>;

    explicit GridFieldCache(LoaderFunction loader);

    std::shared_ptr<const GriddedField2D> get(const GridFieldCacheKey& cache_key) const;

    void clear();

private:
    LoaderFunction loader_;
    mutable std::shared_mutex mutex_;
    mutable std::unordered_map<std::string, std::shared_ptr<const GriddedField2D>> cache_;
};

class RecommendationProviderBase {
public:
    virtual ~RecommendationProviderBase() = default;

    virtual ItuRecommendationKind recommendation_kind() const = 0;
};

class P836Provider : public RecommendationProviderBase {
public:
    virtual RecommendationScalarValue query(const P836Query& query) const = 0;
};

class P837Provider : public RecommendationProviderBase {
public:
    virtual RecommendationScalarValue query(const P837Query& query) const = 0;
};

class P838Provider : public RecommendationProviderBase {
public:
    virtual RecommendationScalarValue query(const P838Query& query) const = 0;
};

class P839Provider : public RecommendationProviderBase {
public:
    virtual RecommendationScalarValue query(const P839Query& query) const = 0;
};

class P836GriddedProvider final : public P836Provider {
public:
    P836GriddedProvider(
        std::shared_ptr<const GridFieldRepository> repository,
        std::shared_ptr<GridFieldCache> cache,
        GridInterpolator2D interpolator = {});

    ItuRecommendationKind recommendation_kind() const override;

    RecommendationScalarValue query(const P836Query& query) const override;

private:
    std::shared_ptr<const GridFieldRepository> repository_;
    std::shared_ptr<GridFieldCache> cache_;
    GridInterpolator2D interpolator_;
};

class P837GriddedProvider final : public P837Provider {
public:
    P837GriddedProvider(
        std::shared_ptr<const GridFieldRepository> repository,
        std::shared_ptr<GridFieldCache> cache,
        GridInterpolator2D interpolator = {});

    ItuRecommendationKind recommendation_kind() const override;

    RecommendationScalarValue query(const P837Query& query) const override;

private:
    std::shared_ptr<const GridFieldRepository> repository_;
    std::shared_ptr<GridFieldCache> cache_;
    GridInterpolator2D interpolator_;
};

class P838GriddedProvider final : public P838Provider {
public:
    P838GriddedProvider(
        std::shared_ptr<const GridFieldRepository> repository,
        std::shared_ptr<GridFieldCache> cache,
        GridInterpolator2D interpolator = {});

    ItuRecommendationKind recommendation_kind() const override;

    RecommendationScalarValue query(const P838Query& query) const override;

private:
    std::shared_ptr<const GridFieldRepository> repository_;
    std::shared_ptr<GridFieldCache> cache_;
    GridInterpolator2D interpolator_;
};

class P839GriddedProvider final : public P839Provider {
public:
    P839GriddedProvider(
        std::shared_ptr<const GridFieldRepository> repository,
        std::shared_ptr<GridFieldCache> cache,
        GridInterpolator2D interpolator = {});

    ItuRecommendationKind recommendation_kind() const override;

    RecommendationScalarValue query(const P839Query& query) const override;

private:
    std::shared_ptr<const GridFieldRepository> repository_;
    std::shared_ptr<GridFieldCache> cache_;
    GridInterpolator2D interpolator_;
};

class InMemoryGriddedField2D final : public GriddedField2D {
public:
    InMemoryGriddedField2D(
        GridAxis latitude_axis,
        GridAxis longitude_axis,
        GridFieldMetadata metadata,
        std::vector<double> values);

    const GridAxis& latitude_axis() const override;

    const GridAxis& longitude_axis() const override;

    const GridFieldMetadata& metadata() const override;

    double value_at(std::size_t latitude_index, std::size_t longitude_index) const override;

private:
    GridAxis latitude_axis_;
    GridAxis longitude_axis_;
    GridFieldMetadata metadata_;
    std::vector<double> values_;
};

class InMemoryGridFieldRepository final : public GridFieldRepository {
public:
    void register_field(
        GridFieldCacheKey cache_key,
        std::shared_ptr<const GriddedField2D> field);

    std::shared_ptr<const GriddedField2D> load_field(
        const GridFieldCacheKey& cache_key) const override;

private:
    mutable std::shared_mutex mutex_;
    std::unordered_map<std::string, std::shared_ptr<const GriddedField2D>> fields_;
};

}  // namespace p620

namespace std {

template <>
struct hash<p620::GridFieldCacheKey> {
    std::size_t operator()(const p620::GridFieldCacheKey& key) const noexcept;
};

}  // namespace std
