#include "season.hpp"

#include "competition.hpp"
#include "fisRules.hpp"

#include <exception>
#include <initializer_list>
#include <iostream>
#include <numeric>
#include <stdexcept>

namespace {

void expect(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

std::vector<CompetitionResult> resultsWithPlaces(const std::vector<Athlete>& athletes,
                                                  std::initializer_list<int> places) {
    std::vector<CompetitionResult> results;
    std::size_t index = 0;
    for (const int place : places) {
        results.push_back(CompetitionResult{
            .athleteId = athletes[index].id,
            .place = place,
            .worldCupPoints = fis::worldCupPointsForPlace(place),
            .firstRoundJump = {},
            .secondRoundJump = std::nullopt,
            .athleteIndex = index
        });
        ++index;
    }
    return results;
}

void testCountbackAndSharedPlaces() {
    const std::vector<Athlete> athletes{{30, "A One", "POL"}, {10, "B Two", "GER"}, {20, "C Three", "AUT"}};
    const auto standings = classifySeason(athletes, {
        resultsWithPlaces(athletes, {1, 2, 3}),
        resultsWithPlaces(athletes, {3, 2, 1})
    });
    expect(standings.size() == 3 && standings[0].worldCupPoints == 160
               && standings[1].worldCupPoints == 160 && standings[2].worldCupPoints == 160,
           "Each athlete should score 160 World Cup points.");
    expect(standings[0].athleteId == 20 && standings[0].place == 1
               && standings[1].athleteId == 30 && standings[1].place == 1
               && standings[2].athleteId == 10 && standings[2].place == 3,
           "A win must break a tie, while identical records must share first place.");

    const std::vector<Athlete> largerRoster{
        {4, "A One", "POL"}, {1, "B Two", "GER"}, {2, "C Three", "AUT"}, {3, "D Four", "JPN"}
    };
    const auto ranked = classifySeason(largerRoster, {
        resultsWithPlaces(largerRoster, {2, 3, 1, 4}),
        resultsWithPlaces(largerRoster, {4, 3, 1, 2}),
        resultsWithPlaces(largerRoster, {4, 3, 1, 2})
    });
    expect(ranked[2].worldCupPoints == 180 && ranked[3].worldCupPoints == 180
               && ranked[2].athleteId == 4 && ranked[2].place == 3 && ranked[3].place == 4,
           "Second places must break a tie when wins are equal.");
}

void testSeasonSimulation() {
    const std::vector<Athlete> athletes{
        {7, "A One", "POL", 0.96, 16.0}, {2, "B Two", "GER", 1.03, 17.0},
        {9, "C Three", "AUT", 1.01, 16.5}, {5, "D Four", "JPN", 0.97, 17.5}
    };
    const std::vector<Competition> calendar{
        {10, "2026-11-21", "Lillehammer", HillType::Large, 123, 140},
        {20, "2027-02-14", "Lahti", HillType::Normal, 90, 100},
        {30, "2027-03-19", "Planica", HillType::Flying, 200, 240}
    };

    std::mt19937 generator{42};
    const auto firstSeason = simulateSeason(athletes, calendar, generator);
    std::mt19937 replay{42};
    const auto secondSeason = simulateSeason(athletes, calendar, replay);
    expect(firstSeason.competitionStandings.size() == calendar.size()
               && firstSeason.standings.size() == athletes.size(),
           "A season must include the complete calendar and roster.");

    std::mt19937 direct{42};
    for (std::size_t index = 0; index < calendar.size(); ++index) {
        const auto expected = simulateCompetition(athletes, calendar[index], direct);
        const auto& actual = firstSeason.competitionStandings[index];
        expect(actual.size() == athletes.size(), "Every athlete must start each competition.");
        for (std::size_t row = 0; row < actual.size(); ++row) {
            expect(actual[row].athleteId == expected[row].athleteId
                       && actual[row].jumpScoreTenths == expected[row].jumpScoreTenths
                       && actual[row].secondRoundJump.has_value(),
                   "Season competitions must use one continuous generator in calendar order.");
        }
    }
    expect(generator == direct && generator == replay, "Unexpected generator state after the season.");

    for (std::size_t index = 0; index < athletes.size(); ++index) {
        const auto& left = firstSeason.standings[index];
        const auto& right = secondSeason.standings[index];
        expect(left.athleteId == right.athleteId && left.place == right.place
                   && left.worldCupPoints == right.worldCupPoints && left.placeCounts == right.placeCounts,
               "Independent seasons with the same seed must have identical standings.");
    }

    const auto nextSeason = simulateSeason(athletes, calendar, generator);
    for (const auto& athlete : nextSeason.standings) {
        const auto starts = std::accumulate(athlete.placeCounts.begin(), athlete.placeCounts.end(),
                                            std::size_t{0});
        expect(starts == calendar.size() && athlete.worldCupPoints <= 300,
               "A new season on the same RNG must start with zero counts and points.");
    }
}

} // namespace

int main() {
    try {
        testCountbackAndSharedPlaces();
        testSeasonSimulation();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    std::cout << "Verified season points, countback, shared places, participation and repeatability.\n";
}
