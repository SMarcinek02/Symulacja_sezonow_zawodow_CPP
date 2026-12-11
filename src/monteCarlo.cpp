#include "monteCarlo.hpp"

#include "fisRules.hpp"
#include "season.hpp"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <tuple>

MonteCarloAccumulator::MonteCarloAccumulator(const std::vector<Athlete>& athletes)
    : totals(athletes.size()), seenAthletes(athletes.size()), seasonSlots(athletes.size()) {
    indexByAthleteId.reserve(athletes.size());
    for (std::size_t index = 0; index < athletes.size(); ++index) {
        if (!indexByAthleteId.emplace(athletes[index].id, index).second) {
            throw std::invalid_argument("Monte Carlo requires unique athlete IDs.");
        }
    }
}

void MonteCarloAccumulator::addSeason(const std::vector<SeasonResult>& standings) {
    if (standings.size() != totals.size()) {
        throw std::invalid_argument("Each simulated season must include the complete roster.");
    }

    constexpr auto maxCount = std::numeric_limits<std::uint64_t>::max();
    if (seasonCount == maxCount) {
        throw std::overflow_error("The season count exceeds the supported range.");
    }

    std::fill(seenAthletes.begin(), seenAthletes.end(), false);
    for (std::size_t row = 0; row < standings.size(); ++row) {
        const auto& result = standings[row];
        const auto athlete = indexByAthleteId.find(result.athleteId);
        if (athlete == indexByAthleteId.end() || seenAthletes[athlete->second] || result.place < 1
            || static_cast<std::size_t>(result.place) > totals.size() || result.worldCupPoints < 0) {
            throw std::invalid_argument("Invalid athlete, place or points in season standings.");
        }
        const auto index = athlete->second;
        if (static_cast<std::uint64_t>(result.worldCupPoints) > maxCount - totals[index].worldCupPoints) {
            throw std::overflow_error("The accumulated World Cup points exceed the supported range.");
        }
        seenAthletes[index] = true;
        seasonSlots[row] = index;
    }

    // Shared places credit every athlete at that place.
    for (std::size_t row = 0; row < standings.size(); ++row) {
        const auto& result = standings[row];
        auto& athleteTotals = totals[seasonSlots[row]];
        athleteTotals.wins += static_cast<std::uint64_t>(result.place == 1);
        athleteTotals.podiums += static_cast<std::uint64_t>(result.place <= 3);
        athleteTotals.top10Finishes += static_cast<std::uint64_t>(result.place <= 10);
        athleteTotals.worldCupPoints += static_cast<std::uint64_t>(result.worldCupPoints);
    }
    ++seasonCount;
}

std::vector<AthleteStatistics> MonteCarloAccumulator::statistics() const {
    if (seasonCount == 0) {
        throw std::logic_error("Statistics require at least one simulated season.");
    }

    const double sampleSize = static_cast<double>(seasonCount);
    std::vector<AthleteStatistics> results;
    results.reserve(totals.size());
    for (std::size_t index = 0; index < totals.size(); ++index) {
        const auto& athlete = totals[index];
        results.push_back({
            index,
            static_cast<double>(athlete.wins) / sampleSize,
            static_cast<double>(athlete.podiums) / sampleSize,
            static_cast<double>(athlete.top10Finishes) / sampleSize,
            static_cast<double>(athlete.worldCupPoints) / sampleSize
        });
    }

    std::sort(results.begin(), results.end(), [this](const AthleteStatistics& left,
                                                   const AthleteStatistics& right) {
        const auto& leftTotals = totals[left.athleteIndex];
        const auto& rightTotals = totals[right.athleteIndex];
        const auto leftCounts = std::tie(leftTotals.wins, leftTotals.podiums,
                                         leftTotals.top10Finishes, leftTotals.worldCupPoints);
        const auto rightCounts = std::tie(rightTotals.wins, rightTotals.podiums,
                                          rightTotals.top10Finishes, rightTotals.worldCupPoints);
        if (leftCounts != rightCounts) {
            return leftCounts > rightCounts;
        }
        return left.athleteIndex < right.athleteIndex;
    });
    return results;
}

std::vector<AthleteStatistics> simulateMonteCarlo(const std::vector<Athlete>& athletes,
                                                 const std::vector<Competition>& calendar,
                                                 std::uint64_t simulationCount,
                                                 std::mt19937& generator) {
    if (simulationCount == 0 || athletes.empty() || calendar.empty()) {
        throw std::invalid_argument("Monte Carlo requires a positive season count, athletes and a calendar.");
    }
    const auto pointsPerWin = static_cast<std::uint64_t>(fis::worldCupPointsForPlace(1));
    const auto maxSimulations = std::numeric_limits<std::uint64_t>::max()
        / pointsPerWin / calendar.size();
    if (simulationCount > maxSimulations) {
        throw std::overflow_error("Too many simulations for this calendar and the 64-bit point total.");
    }

    MonteCarloAccumulator accumulator(athletes);
    SeasonWorkspace workspace;
    for (std::uint64_t simulation = 0; simulation < simulationCount; ++simulation) {
        accumulator.addSeason(simulateSeasonStandings(athletes, calendar, generator, workspace));
    }
    return accumulator.statistics();
}
