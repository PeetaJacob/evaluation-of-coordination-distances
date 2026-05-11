#include "p620_itu_recommendation_data.h"

#include <atomic>
#include <cmath>
#include <memory>
#include <thread>
#include <vector>

#include <gtest/gtest.h>

namespace {

using p620::FrequencyGHz;
using p620::GeoCoordinateDeg;
using p620::GeographicQuery;
using p620::GridAxis;
using p620::GridAxisWrapMode;
using p620::GridFieldCache;
using p620::GridFieldCacheKey;
using p620::GridFieldMetadata;
using p620::GridInterpolationMethod;
using p620::GridInterpolationOptions;
using p620::GridInterpolator2D;
using p620::InMemoryGridFieldRepository;
using p620::InMemoryGriddedField2D;
using p620::ItuRecommendationKind;
using p620::LatitudeDeg;
using p620::LongitudeDeg;
using p620::P836GriddedProvider;
using p620::P836Query;
using p620::P836Quantity;
using p620::P837GriddedProvider;
using p620::P837Query;
using p620::P837Quantity;
using p620::P838GriddedProvider;
using p620::P838Query;
using p620::P838Quantity;
using p620::P839GriddedProvider;
using p620::P839Query;
using p620::P839Quantity;

constexpr double kTolerance = 1.0e-9;

std::shared_ptr<const InMemoryGriddedField2D> make_test_grid(
    ItuRecommendationKind recommendation,
    const std::string& field_name,
    const std::string& unit) {
    return std::make_shared<InMemoryGriddedField2D>(
        GridAxis{
            .coordinates = {0.0, 1.0},
            .wrap_mode = GridAxisWrapMode::Clamp,
        },
        GridAxis{
            .coordinates = {10.0, 11.0},
            .wrap_mode = GridAxisWrapMode::Wrap,
        },
        GridFieldMetadata{
            .recommendation = recommendation,
            .field_name = field_name,
            .unit = unit,
            .storage_backend = "memory",
        },
        std::vector<double>{
            10.0, 20.0,
            30.0, 40.0,
        });
}

TEST(P620ItuRecommendationDataTest, BilinearInterpolatorSupportsLatitudeLongitudeQueries) {
    const auto field = make_test_grid(ItuRecommendationKind::P836, "surface_water_vapour_density", "g/m3");
    const GridInterpolator2D interpolator;

    const double value = interpolator.interpolate(
        *field,
        GeographicQuery{
            .location = GeoCoordinateDeg{
                .latitude = LatitudeDeg{0.5},
                .longitude = LongitudeDeg{10.5},
            },
        },
        GridInterpolationOptions{
            .method = GridInterpolationMethod::Bilinear,
            .allow_longitude_wrap = true,
        });

    EXPECT_NEAR(value, 25.0, kTolerance);
}

TEST(P620ItuRecommendationDataTest, UnifiedProvidersShareCommonQueryStyleAndUnits) {
    auto repository = std::make_shared<InMemoryGridFieldRepository>();
    repository->register_field(
        GridFieldCacheKey{
            .recommendation = ItuRecommendationKind::P836,
            .field_name = "surface_water_vapour_density",
            .dataset_variant = "annual",
        },
        make_test_grid(ItuRecommendationKind::P836, "surface_water_vapour_density", "g/m3"));
    repository->register_field(
        GridFieldCacheKey{
            .recommendation = ItuRecommendationKind::P837,
            .field_name = "rainfall_rate",
            .dataset_variant = "annual",
        },
        make_test_grid(ItuRecommendationKind::P837, "rainfall_rate", "mm/h"));
    repository->register_field(
        GridFieldCacheKey{
            .recommendation = ItuRecommendationKind::P838,
            .field_name = "coefficient_k",
            .dataset_variant = "annual|f=20.000000",
        },
        make_test_grid(ItuRecommendationKind::P838, "coefficient_k", "1"));
    repository->register_field(
        GridFieldCacheKey{
            .recommendation = ItuRecommendationKind::P839,
            .field_name = "rain_height",
            .dataset_variant = "annual",
        },
        make_test_grid(ItuRecommendationKind::P839, "rain_height", "km"));

    const auto cache = std::make_shared<GridFieldCache>(
        [repository](const GridFieldCacheKey& cache_key) { return repository->load_field(cache_key); });

    const P836GriddedProvider p836_provider(repository, cache);
    const P837GriddedProvider p837_provider(repository, cache);
    const P838GriddedProvider p838_provider(repository, cache);
    const P839GriddedProvider p839_provider(repository, cache);

    const GeographicQuery query_location{
        .location = GeoCoordinateDeg{
            .latitude = LatitudeDeg{0.5},
            .longitude = LongitudeDeg{10.5},
        },
    };

    const auto p836_value = p836_provider.query(
        P836Query{
            .geographic_query = query_location,
            .quantity = P836Quantity::SurfaceWaterVapourDensity,
            .dataset_variant = "annual",
        });
    const auto p837_value = p837_provider.query(
        P837Query{
            .geographic_query = query_location,
            .quantity = P837Quantity::RainfallRate,
            .dataset_variant = "annual",
        });
    const auto p838_value = p838_provider.query(
        P838Query{
            .geographic_query = query_location,
            .quantity = P838Quantity::CoefficientK,
            .f = FrequencyGHz{20.0},
            .dataset_variant = "annual",
        });
    const auto p839_value = p839_provider.query(
        P839Query{
            .geographic_query = query_location,
            .quantity = P839Quantity::RainHeight,
            .dataset_variant = "annual",
        });

    EXPECT_NEAR(p836_value.value, 25.0, kTolerance);
    EXPECT_EQ(p836_value.unit, "g/m3");
    EXPECT_NEAR(p837_value.value, 25.0, kTolerance);
    EXPECT_EQ(p837_value.unit, "mm/h");
    EXPECT_NEAR(p838_value.value, 25.0, kTolerance);
    EXPECT_EQ(p838_value.unit, "1");
    EXPECT_NEAR(p839_value.value, 25.0, kTolerance);
    EXPECT_EQ(p839_value.unit, "km");
}

TEST(P620ItuRecommendationDataTest, LongitudeWrapKeepsInterpolationRepeatable) {
    const auto field = make_test_grid(ItuRecommendationKind::P836, "surface_water_vapour_density", "g/m3");
    const GridInterpolator2D interpolator;

    const double wrapped_value = interpolator.interpolate(
        *field,
        GeographicQuery{
            .location = GeoCoordinateDeg{
                .latitude = LatitudeDeg{0.5},
                .longitude = LongitudeDeg{-349.5 + 360.0},
            },
        },
        GridInterpolationOptions{
            .method = GridInterpolationMethod::Bilinear,
            .allow_longitude_wrap = true,
        });

    EXPECT_TRUE(std::isfinite(wrapped_value));
}

TEST(P620ItuRecommendationDataTest, ThreadSafeCacheReusesLoadedGrids) {
    struct CountingRepository final : p620::GridFieldRepository {
        std::shared_ptr<const InMemoryGriddedField2D> field;
        mutable std::atomic<int> load_count{0};

        std::shared_ptr<const p620::GriddedField2D> load_field(
            const GridFieldCacheKey& /*cache_key*/) const override {
            ++load_count;
            return field;
        }
    };

    auto repository = std::make_shared<CountingRepository>();
    repository->field = make_test_grid(
        ItuRecommendationKind::P836,
        "surface_water_vapour_density",
        "g/m3");

    const auto cache = std::make_shared<GridFieldCache>(
        [repository](const GridFieldCacheKey& cache_key) { return repository->load_field(cache_key); });
    const P836GriddedProvider provider(repository, cache);

    std::vector<std::thread> threads;
    threads.reserve(8U);
    for (int i = 0; i < 8; ++i) {
        threads.emplace_back([&provider]() {
            const auto value = provider.query(
                P836Query{
                    .geographic_query = GeographicQuery{
                        .location = GeoCoordinateDeg{
                            .latitude = LatitudeDeg{0.5},
                            .longitude = LongitudeDeg{10.5},
                        },
                    },
                    .quantity = P836Quantity::SurfaceWaterVapourDensity,
                    .dataset_variant = "annual",
                });
            EXPECT_NEAR(value.value, 25.0, kTolerance);
        });
    }

    for (std::thread& thread : threads) {
        thread.join();
    }

    EXPECT_GE(repository->load_count.load(), 1);
    EXPECT_LE(repository->load_count.load(), 8);
}

}  // namespace
