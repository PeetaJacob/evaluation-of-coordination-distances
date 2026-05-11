#pragma once

#include <cstddef>
#include <memory>
#include <vector>

#include "p620_common_types.h"

namespace p620 {

enum class PropagationMode1LowBandPathClassification {
    Inland,
    ColdSea,
    WarmSea,
};

struct PropagationMode1LowBandPathSegment final {
    PropagationMode1LowBandPathClassification classification{};
    DistanceKm length{};
};

struct PropagationMode1LowBandPathPoint final {
    DistanceKm di{};
    DistanceKm d_tm{};
    PropagationMode1LowBandPathClassification effective_sea_classification{};
    bool all_inland{};
    bool all_sea{};
    bool mixed_land_sea{};
};

class PropagationMode1LowBandPathProfile {
public:
    virtual ~PropagationMode1LowBandPathProfile() = default;

    virtual PropagationMode1LowBandPathPoint point_at(DistanceKm di) const = 0;
};

struct PropagationMode1LowBandInput final {
    FrequencyGHz f{};
    TimePercentage p1{};
    DistanceKm dmin{};
    DistanceKm dmax1{};
    DistanceKm s{};
    LossDb Lb_p1{};
    LossDb A_h{};
    std::shared_ptr<const PropagationMode1LowBandPathProfile> profile{};
};

struct PropagationMode1LowBandIterationResult final {
    std::size_t i{};
    DistanceKm di{};
    DistanceKm d_tm{};
    PropagationMode1LowBandPathClassification effective_sea_classification{};
    bool all_inland{};
    bool all_sea{};
    bool mixed_land_sea{};
    LossDb Lbl{};
    LossDb Lbs{};
    LossDb L2{};
    bool threshold_met{};
    bool reached_dmax1{};
};

struct PropagationMode1LowBandOutput final {
    LossDb L1{};
    DistanceKm d1{};
    bool reached_dmax1{};
    std::size_t final_iteration_index{};
    std::vector<PropagationMode1LowBandIterationResult> iterations{};
};

class PropagationMode1LowBandModel final {
public:
    LossDb evaluate_L1(const PropagationMode1LowBandInput& input) const;

    PropagationMode1LowBandIterationResult evaluate_iteration(
        const PropagationMode1LowBandInput& input,
        std::size_t i) const;
};

class PropagationMode1LowBandIterativeSolver final {
public:
    explicit PropagationMode1LowBandIterativeSolver(PropagationMode1LowBandModel model = {});

    PropagationMode1LowBandOutput solve(const PropagationMode1LowBandInput& input) const;

private:
    PropagationMode1LowBandModel model_;
};

class SegmentedPropagationMode1LowBandPathProfile final
    : public PropagationMode1LowBandPathProfile {
public:
    explicit SegmentedPropagationMode1LowBandPathProfile(
        std::vector<PropagationMode1LowBandPathSegment> segments);

    PropagationMode1LowBandPathPoint point_at(DistanceKm di) const override;

private:
    std::vector<PropagationMode1LowBandPathSegment> segments_;
};

}  // namespace p620
