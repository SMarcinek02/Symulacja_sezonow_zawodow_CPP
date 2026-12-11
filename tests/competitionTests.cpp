#include "competition.hpp"

#include <array>
#include <cstddef>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {

void expect(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

std::vector<Athlete> makeAthletes(int count) {
    std::vector<Athlete> athletes;
    for (int id = 1; id <= count; ++id) {
        Athlete athlete;
        athlete.id = id;
        athletes.push_back(athlete);
    }
    return athletes;
}

std::vector<JumpResult> makeDistinctJumps(int count) {
    std::vector<JumpResult> jumps;
    for (int index = 0; index < count; ++index) {
        jumps.push_back({260 - index, 1600 - 10 * index});
    }
    return jumps;
}

void testSmallCompetition() {
    const auto athletes = makeAthletes(4);
    const std::vector<JumpResult> firstJumps{
        {248, 1260}, {256, 1300}, {250, 1260}, {232, 1100}
    };
    const auto firstRound = runFirstRound(athletes, firstJumps);
    expect(firstRound.standings.size() == 4, "Expected four first-round results.");
    expect(firstRound.finalistCount == 4, "All athletes in the small field must advance.");

    constexpr std::array firstRoundIds{2, 1, 3, 4};
    constexpr std::array firstRoundPlaces{1, 2, 2, 4};
    constexpr std::array firstRoundScores{1300, 1260, 1260, 1100};
    for (std::size_t index = 0; index < firstRoundIds.size(); ++index) {
        const auto& result = firstRound.standings[index];
        expect(result.athleteId == firstRoundIds[index], "Wrong first-round order.");
        expect(result.place == firstRoundPlaces[index], "Wrong first-round place.");
        expect(result.jumpScoreTenths == firstRoundScores[index], "Wrong first-round score.");
    }

    // Reverse first-round order: athletes 4, 3, 1, 2.
    const std::vector<JumpResult> secondJumps{
        {240, 1200}, {254, 1290}, {234, 1150}, {250, 1250}
    };
    const auto finalStandings = finishCompetition(firstRound, secondJumps);
    expect(finalStandings.size() == 4, "Expected four final results.");
    constexpr std::array finalIds{2, 3, 1, 4};
    constexpr std::array finalPlaces{1, 1, 3, 4};
    constexpr std::array finalSecondScores{1250, 1290, 1150, 1200};
    constexpr std::array finalTotals{2550, 2550, 2410, 2300};
    constexpr std::array finalWorldCupPoints{100, 100, 60, 50};
    for (std::size_t index = 0; index < finalIds.size(); ++index) {
        const auto& result = finalStandings[index];
        expect(result.athleteId == finalIds[index], "Wrong final order.");
        expect(result.place == finalPlaces[index], "Wrong final place after a podium tie.");
        expect(result.secondRoundJump
                   && result.secondRoundJump->scoreTenths == finalSecondScores[index],
               "The second jump was assigned to the wrong athlete.");
        expect(result.jumpScoreTenths == finalTotals[index], "Wrong sum of both jumps.");
        expect(result.worldCupPoints == finalWorldCupPoints[index], "Wrong World Cup points.");
    }
}

void testCutoffWithoutTie() {
    const auto athletes = makeAthletes(33);
    const auto firstJumps = makeDistinctJumps(33);
    const auto firstRound = runFirstRound(athletes, firstJumps);
    expect(firstRound.finalistCount == 30, "Exactly 30 athletes should advance.");
    const std::vector<JumpResult> secondJumps(30, {240, 1100});
    const auto finalStandings = finishCompetition(firstRound, secondJumps);
    expect(finalStandings.size() == 33, "Eliminated athletes must appear in the final standings.");

    for (std::size_t index = 0; index < finalStandings.size(); ++index) {
        const auto& result = finalStandings[index];
        const int expectedPlace = static_cast<int>(index + 1);
        expect(result.place == expectedPlace && result.athleteId == expectedPlace,
               "Wrong order for a field with distinct scores.");
        expect(result.secondRoundJump.has_value() == (index < 30),
               "Only the 30 qualified athletes should have a second jump.");
        if (index >= 30) {
            expect(result.jumpScoreTenths == firstJumps[index].scoreTenths,
                   "An eliminated athlete must keep the first-round score.");
            expect(result.worldCupPoints == 0, "Places below 30 must receive zero points.");
        }
    }
}

void testCutoffWithTie() {
    const auto athletes = makeAthletes(33);
    auto firstJumps = makeDistinctJumps(33);
    firstJumps[30].scoreTenths = firstJumps[29].scoreTenths;

    const auto firstRound = runFirstRound(athletes, firstJumps);
    expect(firstRound.standings.size() == 33, "Expected 33 first-round results.");
    expect(firstRound.finalistCount == 31, "All athletes tied at the cutoff must advance.");
    expect(firstRound.standings[29].place == 30 && firstRound.standings[30].place == 30,
           "Both cutoff athletes should be in 30th place after the first round.");
    expect(firstRound.standings[31].place == 32, "First-round place 31 should be skipped.");

    const std::vector<JumpResult> secondJumps(31, {240, 1100});
    const auto finalStandings = finishCompetition(firstRound, secondJumps);
    expect(finalStandings.size() == 33, "Expected 33 final results.");
    for (const std::size_t index : {29U, 30U}) {
        const auto& result = finalStandings[index];
        expect(result.secondRoundJump.has_value(), "Both athletes tied at the cutoff must jump.");
        expect(result.place == 30 && result.worldCupPoints == 1,
               "Both athletes tied for final place 30 must receive one point.");
    }
    const auto& nextAthlete = finalStandings[31];
    expect(nextAthlete.place == 32 && nextAthlete.worldCupPoints == 0 && !nextAthlete.secondRoundJump,
           "The next athlete must finish 32nd with no World Cup points.");
}

} // namespace

int main() {
    try {
        testSmallCompetition();
        testCutoffWithoutTie();
        testCutoffWithTie();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }

    std::cout << "Verified first-round standings, qualification, final scores, ties and World Cup points.\n";
}
