#pragma once

#include "types.hpp"

#include <random>

void validateAthleteParameters(const Athlete& athlete);

JumpResult simulateJump(const Athlete& athlete, const Competition& competition,
                        std::mt19937& generator);
