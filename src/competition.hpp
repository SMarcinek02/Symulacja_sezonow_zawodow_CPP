#pragma once

#include "types.hpp"

#include <cstddef>
#include <random>
#include <vector>

struct FirstRoundResult {
    std::vector<CompetitionResult> standings;
    std::size_t finalistCount{};
};

struct CompetitionWorkspace {
    std::vector<JumpResult> firstRoundJumps;
    std::vector<JumpResult> secondRoundJumps;
    FirstRoundResult result;
};

// First-round jumps are supplied in roster order.
FirstRoundResult runFirstRound(const std::vector<Athlete>& athletes,
                               const std::vector<JumpResult>& firstRoundJumps);

// Second-round jumps are supplied in reverse order of the qualified standings.
std::vector<CompetitionResult> finishCompetition(
    FirstRoundResult firstRound, const std::vector<JumpResult>& secondRoundJumps);

std::vector<CompetitionResult> simulateCompetition(const std::vector<Athlete>& athletes,
                                                   const Competition& competition,
                                                   std::mt19937& generator);

// The returned standings are valid until the workspace is used again.
const std::vector<CompetitionResult>& simulateCompetition(const std::vector<Athlete>& athletes,
                                                         const Competition& competition,
                                                         std::mt19937& generator,
                                                         CompetitionWorkspace& workspace);
