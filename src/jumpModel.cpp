#include "jumpModel.hpp"

#include "fisRules.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace {


int roundNonnegative(double value) noexcept {
    if (value < 1.0) {
        return static_cast<int>(std::lround(value));
    }
    const int whole = static_cast<int>(value);
    return whole + (value - whole >= 0.5 ? 1 : 0);
}

}

void validateAthleteParameters(const Athlete& athlete) {
    if (!(athlete.skill >= 0.80 && athlete.skill <= 1.20)) {
        throw std::invalid_argument("Skill must be between 0.80 and 1.20.");
    }
    if (!(athlete.style >= 0.0 && athlete.style <= 20.0)) {
        throw std::invalid_argument("Style must be between 0 and 20.");
    }
}

JumpResult simulateJump(const Athlete& athlete, const Competition& competition,
                        std::mt19937& generator) {
    validateAthleteParameters(athlete);

    // Model bounds relative to K, rounded inward to the nearest half meter.
    const double minDistanceHalfMeters = std::ceil(2.0 * 0.60 * competition.kPoint);
    const double maxDistanceHalfMeters = std::floor(2.0 * 1.25 * competition.kPoint);
    if (competition.kPoint <= 0 || maxDistanceHalfMeters > std::numeric_limits<int>::max()) {
        throw std::invalid_argument("The K point is out of range.");
    }

    // A common performance draw affects both distance and the panel's marks.
    std::normal_distribution<double> standardNormal{0.0, 1.0};
    const double performance = standardNormal(generator);
    const double distanceHalfMeters = 2.0 * competition.kPoint
        * (athlete.skill + 0.04 * performance);
    const double boundedDistance = std::clamp(distanceHalfMeters, minDistanceHalfMeters,
                                              maxDistanceHalfMeters);

    JumpResult result;
    result.distanceHalfMeters = roundNonnegative(boundedDistance);
    const double typicalMark = athlete.style + 0.75 * performance;
    for (auto& markHalfPoints : result.judgeMarksHalfPoints) {
        const double mark = typicalMark + 0.35 * standardNormal(generator);
        markHalfPoints = roundNonnegative(2.0 * std::clamp(mark, 0.0, 20.0));
    }
    result.scoreTenths = fis::jumpScoreTenths(competition, result.distanceHalfMeters,
                                              result.judgeMarksHalfPoints);
    return result;
}
