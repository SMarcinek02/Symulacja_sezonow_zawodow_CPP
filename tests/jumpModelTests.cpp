#include "competition.hpp"
#include "fisRules.hpp"
#include "jumpModel.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <exception>
#include <iostream>
#include <numeric>
#include <optional>
#include <random>
#include <stdexcept>
#include <vector>

namespace {

const Competition largeHill{1, "", "Test Hill", HillType::Large, 125};

void expect(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void expectSameJump(const JumpResult& left, const JumpResult& right, const char* message) {
    expect(left.distanceHalfMeters == right.distanceHalfMeters
               && left.judgeMarksHalfPoints == right.judgeMarksHalfPoints
               && left.scoreTenths == right.scoreTenths,
           message);
}

void testOfficialScoring() {
    const Competition normalHill{2, "", "", HillType::Normal, 90};
    const Competition flyingHill{3, "", "", HillType::Flying, 200};
    const Competition largerHill{4, "", "", HillType::Large, 140};
    constexpr std::array marks{40, 34, 0, 36, 32};
    constexpr std::array tiedExtremes{30, 40, 32, 30, 40};

    expect(fis::jumpScoreTenths(largeHill, 250, marks) == 1110,
           "At K125, 60 distance points plus 51 style points should score 111.0.");
    expect(fis::jumpScoreTenths(largeHill, 250, tiedExtremes) == 1110,
           "Tied extreme marks must each be discarded exactly once.");
    expect(fis::jumpScoreTenths(largeHill, 253, marks) == 1137,
           "1.5 m beyond K125 should add 2.7 distance points.");
    expect(fis::jumpScoreTenths(normalHill, 181, marks) == 1120
               && fis::jumpScoreTenths(normalHill, 179, marks) == 1100,
           "At K90, half a meter is worth one point in either direction.");
    expect(fis::jumpScoreTenths(largerHill, 281, marks) == 1118,
           "At K140, half a meter is worth 0.8 points.");
    expect(fis::jumpScoreTenths(flyingHill, 401, marks) == 1716,
           "Flying hills award 120 points at K, plus 0.6 points per half meter.");
    expect(fis::jumpScoreTenths(largeHill, 0, marks) == 0,
           "The total for a jump must be floored at zero.");
}

void testJumpRepeatabilityAndRanges() {
    const std::array athletes{
        Athlete{1, "", "", 0.80, 0.0},
        Athlete{2, "", "", 1.20, 20.0}
    };
    std::mt19937 firstGenerator{42};
    std::mt19937 secondGenerator{42};
    bool sawHalfMeter = false;
    bool sawHalfPoint = false;

    for (int trial = 0; trial < 256; ++trial) {
        for (const auto& athlete : athletes) {
            const auto jump = simulateJump(athlete, largeHill, firstGenerator);
            expectSameJump(jump, simulateJump(athlete, largeHill, secondGenerator),
                           "The same seed must produce the same jumps.");
            expect(jump.distanceHalfMeters >= 150 && jump.distanceHalfMeters <= 312,
                   "Distance must stay within the K125 model bounds.");
            sawHalfMeter |= jump.distanceHalfMeters % 2 != 0;
            for (const int mark : jump.judgeMarksHalfPoints) {
                expect(mark >= 0 && mark <= 40, "Judge marks must be between 0 and 20.");
                sawHalfPoint |= mark % 2 != 0;
            }
            expect(jump.scoreTenths == fis::jumpScoreTenths(largeHill, jump.distanceHalfMeters,
                                                           jump.judgeMarksHalfPoints),
                   "The model must score the recorded distance and marks.");
        }
    }
    expect(sawHalfMeter && sawHalfPoint, "Distances and marks must use half units.");
}

void testEffectOfAthleteParameters() {
    const Athlete weaker{1, "", "", 0.90, 13.0};
    const Athlete stronger{2, "", "", 1.10, 18.0};
    std::mt19937 generator{107};
    constexpr int sampleSize = 4096;
    int weakerDistance = 0;
    int strongerDistance = 0;
    int weakerMarks = 0;
    int strongerMarks = 0;

    for (int index = 0; index < sampleSize; ++index) {
        const auto weakJump = simulateJump(weaker, largeHill, generator);
        const auto strongJump = simulateJump(stronger, largeHill, generator);
        weakerDistance += weakJump.distanceHalfMeters;
        strongerDistance += strongJump.distanceHalfMeters;
        weakerMarks += std::accumulate(weakJump.judgeMarksHalfPoints.begin(),
                                       weakJump.judgeMarksHalfPoints.end(), 0);
        strongerMarks += std::accumulate(strongJump.judgeMarksHalfPoints.begin(),
                                         strongJump.judgeMarksHalfPoints.end(), 0);
    }

    const double weakerMean = weakerDistance / (2.0 * sampleSize);
    const double strongerMean = strongerDistance / (2.0 * sampleSize);
    expect(std::abs(weakerMean - 112.5) < 1.0 && std::abs(strongerMean - 137.5) < 1.0,
           "Mean distance must follow skill times K.");
    expect((strongerMarks - weakerMarks) / (10.0 * sampleSize) > 4.0,
           "Higher style must produce a higher mean judge mark.");
}

void testSimulatedCompetition() {
    constexpr std::size_t rosterSize = 40;
    std::vector<Athlete> athletes;
    for (std::size_t index = 0; index < rosterSize; ++index) {
        const int id = 1000 - 2 * static_cast<int>(index);
        const double skill = 0.87 + 0.006 * static_cast<double>(index);
        athletes.push_back({id, "", "", skill, 16.0});
    }

    std::mt19937 generator{42};
    const auto standings = simulateCompetition(athletes, largeHill, generator);
    expect(standings.size() == rosterSize, "All 40 athletes must have a final result.");

    // Replay the draws in the prescribed start order to check both athlete assignments.
    std::mt19937 replayGenerator{42};
    std::vector<JumpResult> firstJumps;
    for (const auto& athlete : athletes) {
        firstJumps.push_back(simulateJump(athlete, largeHill, replayGenerator));
    }
    const auto firstRound = runFirstRound(athletes, firstJumps);
    expect(firstRound.finalistCount >= 30 && firstRound.finalistCount < rosterSize,
           "The fixture must exercise finalists and eliminated athletes.");
    std::array<std::optional<JumpResult>, rosterSize> expectedSecondJumps{};
    for (std::size_t remaining = firstRound.finalistCount; remaining > 0; --remaining) {
        const auto athleteIndex = firstRound.standings[remaining - 1].athleteIndex;
        expect(athleteIndex < rosterSize, "Invalid roster index in first-round standings.");
        expectedSecondJumps[athleteIndex] = simulateJump(athletes[athleteIndex], largeHill,
                                                       replayGenerator);
    }
    expect(generator == replayGenerator, "Both rounds must use the same generator in sequence.");

    std::array<bool, rosterSize> seen{};
    int expectedPlace = 1;
    for (std::size_t index = 0; index < standings.size(); ++index) {
        const auto& result = standings[index];
        const auto athleteIndex = result.athleteIndex;
        expect(athleteIndex < rosterSize && !seen[athleteIndex],
               "Each roster entry must appear exactly once.");
        seen[athleteIndex] = true;
        expect(result.athleteId == athletes[athleteIndex].id, "Wrong athlete ID.");
        expectSameJump(result.firstRoundJump, firstJumps[athleteIndex], "Wrong first jump.");

        const auto& expectedSecondJump = expectedSecondJumps[athleteIndex];
        expect(result.secondRoundJump.has_value() == expectedSecondJump.has_value()
                   && result.secondRoundJump.has_value() == (index < firstRound.finalistCount),
               "Only the finalists must jump twice and rank ahead of eliminated athletes.");
        int expectedTotal = result.firstRoundJump.scoreTenths;
        if (expectedSecondJump) {
            expectSameJump(*result.secondRoundJump, *expectedSecondJump, "Wrong second jump.");
            expectedTotal += expectedSecondJump->scoreTenths;
        }
        expect(result.jumpScoreTenths == expectedTotal, "Wrong total after simulated jumps.");
        if (index > 0) {
            const int previousTotal = standings[index - 1].jumpScoreTenths;
            expect(previousTotal >= expectedTotal, "Final totals must be sorted descending.");
            if (previousTotal != expectedTotal) {
                expectedPlace = static_cast<int>(index + 1);
            }
        }
        expect(result.place == expectedPlace, "Wrong final place after simulated jumps.");
        expect(result.worldCupPoints == fis::worldCupPointsForPlace(expectedPlace),
               "Wrong World Cup points after simulated jumps.");
    }
}

} // namespace

int main() {
    try {
        testOfficialScoring();
        testJumpRepeatabilityAndRanges();
        testEffectOfAthleteParameters();
        testSimulatedCompetition();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }

    std::cout << "Verified ICR scoring, seeded draws, athlete parameters and simulated standings.\n";
}
