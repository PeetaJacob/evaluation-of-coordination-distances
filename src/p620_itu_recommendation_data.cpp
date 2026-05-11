#include "p620_itu_recommendation_data.h"

#include <algorithm>
#include <cmath>
#include <sstream>
#include <stdexcept>
#include <string>

namespace p620 {
namespace {

constexpr double kMinimumPositive = 1.0e-12;
constexpr double kLongitudePeriodDegrees = 360.0;
constexpr double kLongitudeHalfRangeDegrees = 180.0;

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::invalid_argument(message);
    }
}

double clamp_positive(double value) {
    if (!std::isfinite(value)) {
        throw std::invalid_argument("Encountered a non-finite numeric value.");
    }
    return std::max(value, kMinimumPositive);
}

std::string cache_key_to_string(const GridFieldCacheKey& cache_key) {
    return std::to_string(static_cast<int>(cache_key.recommendation)) + "|" +
           cache_key.field_name + "|" + cache_key.dataset_variant;
}

void validate_location(const GeographicQuery& geographic_query) {
    require(
        geographic_query.location.latitude.value >= -90.0 &&
            geographic_query.location.latitude.value <= 90.0,
        "Latitude must be in the range [-90, 90] degrees.");
    require(
        geographic_query.location.longitude.value >= -180.0 &&
            geographic_query.location.longitude.value <= 180.0,
        "Longitude must be in the range [-180, 180] degrees.");
}

double wrap_longitude(double longitude_degrees) {
    double wrapped = std::fmod(
        longitude_degrees + kLongitudeHalfRangeDegrees,
        kLongitudePeriodDegrees);
    if (wrapped < 0.0) {
        wrapped += kLongitudePeriodDegrees;
    }
    return wrapped - kLongitudeHalfRangeDegrees;
}

struct AxisBracket final {
    std::size_t lower_index{};
    std::size_t upper_index{};
    double weight{};
};

AxisBracket locate_axis(
    const GridAxis& axis,
    double coordinate,
    bool allow_wrap) {
    require(!axis.coordinates.empty(), "Grid axis coordinates must not be empty.");

    if (axis.coordinates.size() == 1U) {
        return AxisBracket{.lower_index = 0U, .upper_index = 0U, .weight = 0.0};
    }

    double adjusted_coordinate = coordinate;
    if (allow_wrap && axis.wrap_mode == GridAxisWrapMode::Wrap) {
        adjusted_coordinate = wrap_longitude(adjusted_coordinate);
    }

    const auto upper = std::lower_bound(
        axis.coordinates.begin(),
        axis.coordinates.end(),
        adjusted_coordinate);

    if (upper == axis.coordinates.begin()) {
        return AxisBracket{.lower_index = 0U, .upper_index = 0U, .weight = 0.0};
    }

    if (upper == axis.coordinates.end()) {
        return AxisBracket{
            .lower_index = axis.coordinates.size() - 1U,
            .upper_index = axis.coordinates.size() - 1U,
            .weight = 0.0,
        };
    }

    const std::size_t upper_index =
        static_cast<std::size_t>(upper - axis.coordinates.begin());
    const std::size_t lower_index = upper_index - 1U;
    const double lower_coordinate = axis.coordinates[lower_index];
    const double upper_coordinate = axis.coordinates[upper_index];
    const double denominator = clamp_positive(upper_coordinate - lower_coordinate);

    return AxisBracket{
        .lower_index = lower_index,
        .upper_index = upper_index,
        .weight = (adjusted_coordinate - lower_coordinate) / denominator,
    };
}

RecommendationScalarValue interpolate_value(
    const GriddedField2D& field,
    double scalar_value) {
    return RecommendationScalarValue{
        .value = scalar_value,
        .unit = field.metadata().unit,
        .metadata = field.metadata(),
    };
}

GridFieldCacheKey make_p836_cache_key(const P836Query& query) {
    const std::string field_name =
        query.quantity == P836Quantity::SurfaceWaterVapourDensity
            ? "surface_water_vapour_density"
            : "total_columnar_water_vapour_content";
    return GridFieldCacheKey{
        .recommendation = ItuRecommendationKind::P836,
        .field_name = field_name,
        .dataset_variant = query.dataset_variant,
    };
}

GridFieldCacheKey make_p837_cache_key(const P837Query& query) {
    return GridFieldCacheKey{
        .recommendation = ItuRecommendationKind::P837,
        .field_name = "rainfall_rate",
        .dataset_variant = query.dataset_variant,
    };
}

GridFieldCacheKey make_p838_cache_key(const P838Query& query) {
    const std::string field_name =
        query.quantity == P838Quantity::CoefficientK ? "coefficient_k" : "coefficient_alpha";
    return GridFieldCacheKey{
        .recommendation = ItuRecommendationKind::P838,
        .field_name = field_name,
        .dataset_variant = query.dataset_variant + "|f=" + std::to_string(query.f.value),
    };
}

GridFieldCacheKey make_p839_cache_key(const P839Query& query) {
    const std::string field_name =
        query.quantity == P839Quantity::RainHeight
            ? "rain_height"
            : "zero_degree_isotherm_height";
    return GridFieldCacheKey{
        .recommendation = ItuRecommendationKind::P839,
        .field_name = field_name,
        .dataset_variant = query.dataset_variant,
    };
}

}  // namespace

double GridInterpolator2D::interpolate(
    const GriddedField2D& field,
    const GeographicQuery& geographic_query,
    const GridInterpolationOptions& options) const {
    validate_location(geographic_query);

    const AxisBracket latitude_bracket =
        locate_axis(field.latitude_axis(), geographic_query.location.latitude.value, false);
    const AxisBracket longitude_bracket =
        locate_axis(
            field.longitude_axis(),
            geographic_query.location.longitude.value,
            options.allow_longitude_wrap);

    switch (options.method) {
    case GridInterpolationMethod::NearestNeighbor: {
        const std::size_t latitude_index =
            latitude_bracket.weight < 0.5 ? latitude_bracket.lower_index : latitude_bracket.upper_index;
        const std::size_t longitude_index =
            longitude_bracket.weight < 0.5 ? longitude_bracket.lower_index : longitude_bracket.upper_index;
        return field.value_at(latitude_index, longitude_index);
    }
    case GridInterpolationMethod::Bilinear: {
        const double value_00 =
            field.value_at(latitude_bracket.lower_index, longitude_bracket.lower_index);
        const double value_01 =
            field.value_at(latitude_bracket.lower_index, longitude_bracket.upper_index);
        const double value_10 =
            field.value_at(latitude_bracket.upper_index, longitude_bracket.lower_index);
        const double value_11 =
            field.value_at(latitude_bracket.upper_index, longitude_bracket.upper_index);

        const double longitude_low =
            value_00 + (value_01 - value_00) * longitude_bracket.weight;
        const double longitude_high =
            value_10 + (value_11 - value_10) * longitude_bracket.weight;
        return longitude_low + (longitude_high - longitude_low) * latitude_bracket.weight;
    }
    case GridInterpolationMethod::Bicubic:
        throw std::logic_error(
            "Bicubic interpolation is reserved for future higher-order gridded datasets.");
    }

    throw std::logic_error("Unsupported interpolation method.");
}

GridFieldCache::GridFieldCache(LoaderFunction loader)
    : loader_(std::move(loader)) {
    require(static_cast<bool>(loader_), "Grid field cache loader must not be empty.");
}

std::shared_ptr<const GriddedField2D> GridFieldCache::get(const GridFieldCacheKey& cache_key) const {
    const std::string key = cache_key_to_string(cache_key);
    {
        std::shared_lock lock(mutex_);
        const auto cached = cache_.find(key);
        if (cached != cache_.end()) {
            return cached->second;
        }
    }

    std::shared_ptr<const GriddedField2D> loaded_field = loader_(cache_key);
    require(loaded_field != nullptr, "The grid field loader returned null.");

    std::unique_lock lock(mutex_);
    const auto [iterator, inserted] = cache_.emplace(key, loaded_field);
    if (!inserted) {
        return iterator->second;
    }
    return loaded_field;
}

void GridFieldCache::clear() {
    std::unique_lock lock(mutex_);
    cache_.clear();
}

P836GriddedProvider::P836GriddedProvider(
    std::shared_ptr<const GridFieldRepository> repository,
    std::shared_ptr<GridFieldCache> cache,
    GridInterpolator2D interpolator)
    : repository_(std::move(repository)),
      cache_(std::move(cache)),
      interpolator_(std::move(interpolator)) {
    require(repository_ != nullptr, "P.836 repository must not be null.");
    require(cache_ != nullptr, "P.836 cache must not be null.");
}

ItuRecommendationKind P836GriddedProvider::recommendation_kind() const {
    return ItuRecommendationKind::P836;
}

RecommendationScalarValue P836GriddedProvider::query(const P836Query& query) const {
    validate_location(query.geographic_query);
    const std::shared_ptr<const GriddedField2D> field = cache_->get(make_p836_cache_key(query));
    const double scalar_value =
        interpolator_.interpolate(*field, query.geographic_query, query.interpolation);
    return interpolate_value(*field, scalar_value);
}

P837GriddedProvider::P837GriddedProvider(
    std::shared_ptr<const GridFieldRepository> repository,
    std::shared_ptr<GridFieldCache> cache,
    GridInterpolator2D interpolator)
    : repository_(std::move(repository)),
      cache_(std::move(cache)),
      interpolator_(std::move(interpolator)) {
    require(repository_ != nullptr, "P.837 repository must not be null.");
    require(cache_ != nullptr, "P.837 cache must not be null.");
}

ItuRecommendationKind P837GriddedProvider::recommendation_kind() const {
    return ItuRecommendationKind::P837;
}

RecommendationScalarValue P837GriddedProvider::query(const P837Query& query) const {
    validate_location(query.geographic_query);
    const std::shared_ptr<const GriddedField2D> field = cache_->get(make_p837_cache_key(query));
    const double scalar_value =
        interpolator_.interpolate(*field, query.geographic_query, query.interpolation);
    return interpolate_value(*field, scalar_value);
}

P838GriddedProvider::P838GriddedProvider(
    std::shared_ptr<const GridFieldRepository> repository,
    std::shared_ptr<GridFieldCache> cache,
    GridInterpolator2D interpolator)
    : repository_(std::move(repository)),
      cache_(std::move(cache)),
      interpolator_(std::move(interpolator)) {
    require(repository_ != nullptr, "P.838 repository must not be null.");
    require(cache_ != nullptr, "P.838 cache must not be null.");
}

ItuRecommendationKind P838GriddedProvider::recommendation_kind() const {
    return ItuRecommendationKind::P838;
}

RecommendationScalarValue P838GriddedProvider::query(const P838Query& query) const {
    validate_location(query.geographic_query);
    const std::shared_ptr<const GriddedField2D> field = cache_->get(make_p838_cache_key(query));
    const double scalar_value =
        interpolator_.interpolate(*field, query.geographic_query, query.interpolation);
    return interpolate_value(*field, scalar_value);
}

P839GriddedProvider::P839GriddedProvider(
    std::shared_ptr<const GridFieldRepository> repository,
    std::shared_ptr<GridFieldCache> cache,
    GridInterpolator2D interpolator)
    : repository_(std::move(repository)),
      cache_(std::move(cache)),
      interpolator_(std::move(interpolator)) {
    require(repository_ != nullptr, "P.839 repository must not be null.");
    require(cache_ != nullptr, "P.839 cache must not be null.");
}

ItuRecommendationKind P839GriddedProvider::recommendation_kind() const {
    return ItuRecommendationKind::P839;
}

RecommendationScalarValue P839GriddedProvider::query(const P839Query& query) const {
    validate_location(query.geographic_query);
    const std::shared_ptr<const GriddedField2D> field = cache_->get(make_p839_cache_key(query));
    const double scalar_value =
        interpolator_.interpolate(*field, query.geographic_query, query.interpolation);
    return interpolate_value(*field, scalar_value);
}

InMemoryGriddedField2D::InMemoryGriddedField2D(
    GridAxis latitude_axis,
    GridAxis longitude_axis,
    GridFieldMetadata metadata,
    std::vector<double> values)
    : latitude_axis_(std::move(latitude_axis)),
      longitude_axis_(std::move(longitude_axis)),
      metadata_(std::move(metadata)),
      values_(std::move(values)) {
    require(!latitude_axis_.coordinates.empty(), "Latitude axis must not be empty.");
    require(!longitude_axis_.coordinates.empty(), "Longitude axis must not be empty.");
    require(
        values_.size() ==
            latitude_axis_.coordinates.size() * longitude_axis_.coordinates.size(),
        "The in-memory grid values do not match the declared axis dimensions.");
}

const GridAxis& InMemoryGriddedField2D::latitude_axis() const {
    return latitude_axis_;
}

const GridAxis& InMemoryGriddedField2D::longitude_axis() const {
    return longitude_axis_;
}

const GridFieldMetadata& InMemoryGriddedField2D::metadata() const {
    return metadata_;
}

double InMemoryGriddedField2D::value_at(
    std::size_t latitude_index,
    std::size_t longitude_index) const {
    require(latitude_index < latitude_axis_.coordinates.size(), "Latitude index out of range.");
    require(longitude_index < longitude_axis_.coordinates.size(), "Longitude index out of range.");
    const std::size_t linear_index =
        latitude_index * longitude_axis_.coordinates.size() + longitude_index;
    return values_[linear_index];
}

void InMemoryGridFieldRepository::register_field(
    GridFieldCacheKey cache_key,
    std::shared_ptr<const GriddedField2D> field) {
    require(field != nullptr, "Registered gridded field must not be null.");
    std::unique_lock lock(mutex_);
    fields_[cache_key_to_string(cache_key)] = std::move(field);
}

std::shared_ptr<const GriddedField2D> InMemoryGridFieldRepository::load_field(
    const GridFieldCacheKey& cache_key) const {
    std::shared_lock lock(mutex_);
    const auto iterator = fields_.find(cache_key_to_string(cache_key));
    if (iterator == fields_.end()) {
        throw std::out_of_range("Requested gridded field is not registered in the repository.");
    }
    return iterator->second;
}

}  // namespace p620

std::size_t std::hash<p620::GridFieldCacheKey>::operator()(
    const p620::GridFieldCacheKey& key) const noexcept {
    const std::size_t h1 = std::hash<int>{}(static_cast<int>(key.recommendation));
    const std::size_t h2 = std::hash<std::string>{}(key.field_name);
    const std::size_t h3 = std::hash<std::string>{}(key.dataset_variant);
    return h1 ^ (h2 << 1U) ^ (h3 << 2U);
}
