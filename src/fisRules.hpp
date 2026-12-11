#pragma once

#include "types.hpp"

namespace fis {

// Award points for a one-based competition place -> Places outside 1-30 score zero.
int worldCupPointsForPlace(int place) noexcept;

// ICR meter value in tenths of a point -> Unsupported hill configurations throw.
int pointsPerMeterTenths(const Competition& competition);

// ICR distance and style scoring -> Marks are supplied in half-point units.
int jumpScoreTenths(const Competition& competition, int distanceHalfMeters,
                    const std::array<int, 5>& judgeMarksHalfPoints);

}
