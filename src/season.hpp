#pragma once

#include "competition.hpp"
#include "types.hpp"

#include <random>
#include <vector>

struct SeasonSummary {
    std::vector<SeasonResult> standings;
    std::vector<std::vector<CompetitionResult>> competitionStandings;
};

struct SeasonWorkspace {
    std::vector<SeasonResult> standings;
    std::vector<bool> seenAthletes;
    CompetitionWorkspace competition;
};

// Each competition must contain one result per athlete in the supplied roster.
std::vector<SeasonResult> classifySeason(
    const std::vector<Athlete>& athletes,
    const std::vector<std::vector<CompetitionResult>>& competitionStandings);

// Competitions run in calendar order using the caller's generator.
SeasonSummary simulateSeason(const std::vector<Athlete>& athletes,
                             const std::vector<Competition>& calendar,
                             std::mt19937& generator);

// Runs the same season without keeping competition results.
const std::vector<SeasonResult>& simulateSeasonStandings(const std::vector<Athlete>& athletes,
                                                        const std::vector<Competition>& calendar,
                                                        std::mt19937& generator,
                                                        SeasonWorkspace& workspace);
