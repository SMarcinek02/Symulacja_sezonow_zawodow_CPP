#include "csv.hpp"
#include "fisRules.hpp"
#include "monteCarlo.hpp"
#include "season.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <numeric>
#include <random>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace {

void expect(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

std::vector<SeasonResult> standingsFromPlaces(const std::array<int, 12>& places) {
    std::vector<SeasonResult> standings;
    for (std::size_t index = 0; index < places.size(); ++index) {
        standings.push_back(SeasonResult{
            .athleteId = static_cast<int>(index + 1),
            .place = places[index],
            .worldCupPoints = fis::worldCupPointsForPlace(places[index]),
            .athleteIndex = index,
            .placeCounts = {}
        });
    }
    return standings;
}

void testProbabilitiesAndSharedPlaces() {
    std::vector<Athlete> athletes(12);
    for (std::size_t index = 0; index < athletes.size(); ++index) {
        athletes[index].id = static_cast<int>(index + 1);
    }
    MonteCarloAccumulator accumulator(athletes);
    accumulator.addSeason(standingsFromPlaces({1, 1, 3, 3, 5, 6, 7, 8, 9, 10, 10, 12}));
    accumulator.addSeason(standingsFromPlaces({2, 4, 1, 3, 5, 6, 7, 8, 9, 11, 10, 12}));
    const auto statistics = accumulator.statistics();
    expect(statistics.size() == 12, "All athletes require statistics.");

    std::array<AthleteStatistics, 12> byAthlete{};
    double previousWinProbability = 1.0;
    double winProbabilitySum = 0.0;
    for (const auto& result : statistics) {
        expect(result.winProbability >= 0.0 && result.winProbability <= result.podiumProbability
                   && result.podiumProbability <= result.top10Probability
                   && result.top10Probability <= 1.0,
               "Probabilities must be in [0, 1] and their events must be nested.");
        expect(previousWinProbability >= result.winProbability, "Win probabilities must be sorted.");
        previousWinProbability = result.winProbability;
        winProbabilitySum += result.winProbability;
        byAthlete.at(result.athleteIndex) = result;
    }

    expect(byAthlete[0].winProbability == 0.5 && byAthlete[1].winProbability == 0.5
               && winProbabilitySum == 1.5,
           "Both athletes tied for first must receive win credit without renormalization.");
    expect(byAthlete[2].podiumProbability == 1.0 && byAthlete[3].podiumProbability == 1.0
               && byAthlete[1].podiumProbability == 0.5,
           "All shared third places must count as podium finishes.");
    expect(byAthlete[9].top10Probability == 0.5 && byAthlete[10].top10Probability == 1.0
               && byAthlete[11].top10Probability == 0.0,
           "Shared tenth places must count, while eleventh and twelfth places must not.");
    expect(byAthlete[0].averageWorldCupPoints == 90.0 && byAthlete[1].averageWorldCupPoints == 75.0,
           "Average World Cup points must divide the total by the number of seasons.");
}

void testStatisticsFollowAthleteIds() {
    const std::vector<Athlete> athletes{{40, "A One", "POL"}, {7, "B Two", "GER"}};
    MonteCarloAccumulator accumulator(athletes);
    const SeasonResult first{.athleteId = 7, .place = 1, .worldCupPoints = 100,
                             .athleteIndex = 0, .placeCounts = {}};
    const SeasonResult second{.athleteId = 40, .place = 2, .worldCupPoints = 80,
                              .athleteIndex = 1, .placeCounts = {}};
    accumulator.addSeason({first, second});
    const auto statistics = accumulator.statistics();
    expect(statistics[0].athleteIndex == 1 && statistics[0].winProbability == 1.0
               && statistics[0].averageWorldCupPoints == 100.0
               && statistics[1].athleteIndex == 0 && statistics[1].averageWorldCupPoints == 80.0,
           "Statistics must follow athlete IDs even when the incoming roster indices differ.");
}

void testMonteCarloAgainstSingleSeasons() {
    const std::vector<Athlete> athletes{
        {8, "A One", "POL", 0.95, 16.0}, {3, "B Two", "GER", 1.00, 17.0},
        {1, "C Three", "AUT", 1.02, 16.0}, {4, "D Four", "JPN", 0.97, 17.0}
    };
    const std::vector<Competition> calendar{
        {1, "2026-11-21", "Lillehammer", HillType::Large, 123, 140},
        {2, "2027-03-19", "Planica", HillType::Flying, 200, 240}
    };
    constexpr int sampleSize = 24;
    std::mt19937 generator{42};
    std::mt19937 repeatGenerator{42};
    std::mt19937 directGenerator{42};
    const auto actual = simulateMonteCarlo(athletes, calendar, sampleSize, generator);
    const auto repeated = simulateMonteCarlo(athletes, calendar, sampleSize, repeatGenerator);
    expect(actual.size() == athletes.size() && repeated.size() == athletes.size(),
           "Both runs must report every athlete.");

    struct ExpectedCounts {
        int wins{};
        int podiums{};
        std::int64_t points{};
    };
    std::vector<ExpectedCounts> expected(athletes.size());
    for (int simulation = 0; simulation < sampleSize; ++simulation) {
        const auto season = simulateSeason(athletes, calendar, directGenerator);
        for (const auto& result : season.standings) {
            const auto competitionCount = std::accumulate(result.placeCounts.begin(),
                                                          result.placeCounts.end(), std::size_t{0});
            expect(result.worldCupPoints <= 200 && competitionCount == calendar.size(),
                   "Each season must begin without points or place counts from the previous one.");
            auto& athlete = expected[result.athleteIndex];
            athlete.wins += result.place == 1;
            athlete.podiums += result.place <= 3;
            athlete.points += result.worldCupPoints;
        }
    }
    expect(generator == directGenerator && generator == repeatGenerator,
           "Each run must consume a continuous, reproducible stream of random numbers.");

    for (std::size_t index = 0; index < actual.size(); ++index) {
        const auto& result = actual[index];
        const auto& replay = repeated[index];
        const auto& counts = expected.at(result.athleteIndex);
        expect(result.athleteIndex == replay.athleteIndex
                   && result.winProbability == replay.winProbability
                   && result.podiumProbability == replay.podiumProbability
                   && result.top10Probability == replay.top10Probability
                   && result.averageWorldCupPoints == replay.averageWorldCupPoints,
               "Identical seeds and simulation counts must give identical statistics.");
        expect(result.winProbability == static_cast<double>(counts.wins) / sampleSize
                   && result.podiumProbability == static_cast<double>(counts.podiums) / sampleSize
                   && result.top10Probability == 1.0
                   && result.averageWorldCupPoints == static_cast<double>(counts.points) / sampleSize,
               "Monte Carlo must agree with the individual season results and reset their points.");
    }
}

void testCsvExport() {
    const std::vector<Athlete> athletes{{7, "Anna \"Dee\", Jr.", "GER"}, {9, "Jan Nowak", "POL"}};
    const std::vector<AthleteStatistics> statistics{
        {0, 0.25, 0.5, 0.75, 120.5},
        {1, 0.0, 0.25, 1.0, 80.25}
    };
    std::ostringstream output;
    writeMonteCarloCsv(output, athletes, statistics);
    expect(output.str() ==
               "id,name,nation,winProbabilityPercent,podiumProbabilityPercent,"
               "top10ProbabilityPercent,averageWorldCupPoints\n"
               "7,\"Anna \"\"Dee\"\", Jr.\",GER,25.000000,50.000000,75.000000,120.500000\n"
               "9,Jan Nowak,POL,0.000000,25.000000,100.000000,80.250000\n",
           "CSV must export all rows, percentages, averages and escaped names.");
}

} // namespace

int main() {
    try {
        testProbabilitiesAndSharedPlaces();
        testStatisticsFollowAthleteIds();
        testMonteCarloAgainstSingleSeasons();
        testCsvExport();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    std::cout << "Verified probabilities, shared places, independent seasons and CSV export.\n";
}
