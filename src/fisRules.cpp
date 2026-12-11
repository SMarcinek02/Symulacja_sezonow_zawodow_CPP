#include "fisRules.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <limits>
#include <numeric>
#include <stdexcept>

namespace fis {
namespace {

// FIS World Cup Ski Jumping Men 2026/2027
constexpr std::array<int, 30> worldCupPoints{
    100, 80, 60, 50, 45, 40, 36, 32, 29, 26,
     24, 22, 20, 18, 16, 15, 14, 13, 12, 11,
     10,  9,  8,  7,  6,  5,  4,  3,  2,  1
};

struct MeterValue {
    int minK;
    int maxK;
    int pointsPerMeterTenths;
};

constexpr std::array nonFlyingMeterValues{
    MeterValue{20, 24, 48}, MeterValue{25, 29, 44}, MeterValue{30, 34, 40},
    MeterValue{35, 39, 36}, MeterValue{40, 49, 32}, MeterValue{50, 59, 28},
    MeterValue{60, 69, 24}, MeterValue{70, 79, 22}, MeterValue{80, 99, 20},
    MeterValue{100, 134, 18}, MeterValue{135, 164, 16}
};

}

int pointsPerMeterTenths(const Competition& competition) {
    if (competition.hillType == HillType::Flying && competition.kPoint >= 180) {
        return 12;
    }

    if (competition.hillType == HillType::Normal || competition.hillType == HillType::Large) {
        for (const auto& value : nonFlyingMeterValues) {
            if (competition.kPoint >= value.minK && competition.kPoint <= value.maxK) {
                return value.pointsPerMeterTenths;
            }
        }
    }

    throw std::invalid_argument("The K point is unsupported for this hill type.");
}

int worldCupPointsForPlace(int place) noexcept {
    if (place < 1 || place > static_cast<int>(worldCupPoints.size())) {
        return 0;
    }

    return worldCupPoints[static_cast<std::size_t>(place - 1)];
}

int jumpScoreTenths(const Competition& competition, int distanceHalfMeters,
                    const std::array<int, 5>& judgeMarksHalfPoints) {
    const auto [lowest, highest] = std::minmax_element(judgeMarksHalfPoints.begin(),
                                                       judgeMarksHalfPoints.end());
    if (distanceHalfMeters < 0 || *lowest < 0 || *highest > 40) {
        throw std::invalid_argument("Invalid jump distance or judge marks.");
    }

    const int sumOfMarks = std::accumulate(judgeMarksHalfPoints.begin(),
                                          judgeMarksHalfPoints.end(), 0);
    const int styleTenths = (sumOfMarks - *lowest - *highest) * 5;

    const int baseTenths = competition.hillType == HillType::Flying ? 1200 : 600;
    const auto distanceFromKHalfMeters = distanceHalfMeters - 2LL * competition.kPoint;
    const auto distanceTenths = baseTenths
        + distanceFromKHalfMeters * (pointsPerMeterTenths(competition) / 2);
    const auto totalTenths = distanceTenths + styleTenths;
    if (totalTenths > std::numeric_limits<int>::max()) {
        throw std::overflow_error("The jump score is too large.");
    }
    return static_cast<int>(std::max(0LL, totalTenths)); // ICR 433.3.
}

}
