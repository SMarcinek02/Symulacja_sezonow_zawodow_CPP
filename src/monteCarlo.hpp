#pragma once

#include "types.hpp"

#include <cstddef>
#include <cstdint>
#include <random>
#include <unordered_map>
#include <vector>

struct AthleteStatistics {
    std::size_t athleteIndex{};
    double winProbability{};
    double podiumProbability{};
    double top10Probability{};
    double averageWorldCupPoints{};
};

class MonteCarloAccumulator {
public:
    explicit MonteCarloAccumulator(const std::vector<Athlete>& athletes);

    void addSeason(const std::vector<SeasonResult>& standings);
    std::vector<AthleteStatistics> statistics() const;

private:
    struct AthleteTotals {
        std::uint64_t wins{};
        std::uint64_t podiums{};
        std::uint64_t top10Finishes{};
        std::uint64_t worldCupPoints{};
    };

    std::vector<AthleteTotals> totals;
    std::unordered_map<int, std::size_t> indexByAthleteId;
    std::vector<bool> seenAthletes;
    std::vector<std::size_t> seasonSlots;
    std::uint64_t seasonCount{};
};

std::vector<AthleteStatistics> simulateMonteCarlo(const std::vector<Athlete>& athletes,
                                                 const std::vector<Competition>& calendar,
                                                 std::uint64_t simulationCount,
                                                 std::mt19937& generator);
