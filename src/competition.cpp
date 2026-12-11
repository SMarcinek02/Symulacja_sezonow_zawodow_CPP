#include "competition.hpp"

#include "fisRules.hpp"
#include "jumpModel.hpp"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <utility>

namespace {

constexpr int finalPlaceLimit = 30;

bool higherJumpScore(const CompetitionResult& left, const CompetitionResult& right) {
    if (left.jumpScoreTenths != right.jumpScoreTenths) {
        return left.jumpScoreTenths > right.jumpScoreTenths;
    }
    return left.athleteId < right.athleteId;
}

void assignPlaces(std::vector<CompetitionResult>& standings) {
    int place = 0;
    for (std::size_t index = 0; index < standings.size(); ++index) {
        auto& result = standings[index];
        if (index == 0 || result.jumpScoreTenths != standings[index - 1].jumpScoreTenths) {
            place = static_cast<int>(index + 1);
        }
        result.place = place;
    }
}

void rankFirstRound(const std::vector<Athlete>& athletes,
                    const std::vector<JumpResult>& firstRoundJumps, FirstRoundResult& firstRound) {
    if (firstRoundJumps.size() != athletes.size()) {
        throw std::invalid_argument("The first round requires one jump per athlete.");
    }

    auto& standings = firstRound.standings;
    standings.clear();
    standings.reserve(athletes.size());
    for (std::size_t index = 0; index < athletes.size(); ++index) {
        const auto& jump = firstRoundJumps[index];
        if (jump.scoreTenths < 0) {
            throw std::invalid_argument("Jump scores must be non-negative.");
        }
        standings.push_back(CompetitionResult{
            .athleteId = athletes[index].id,
            .jumpScoreTenths = jump.scoreTenths,
            .firstRoundJump = jump,
            .secondRoundJump = std::nullopt,
            .athleteIndex = index
        });
    }

    std::sort(standings.begin(), standings.end(), higherJumpScore);
    assignPlaces(standings);
    const auto firstEliminated = std::find_if(standings.begin(), standings.end(),
        [](const CompetitionResult& result) { return result.place > finalPlaceLimit; });
    firstRound.finalistCount = static_cast<std::size_t>(firstEliminated - standings.begin());
}

void rankFinalRound(FirstRoundResult& firstRound, const std::vector<JumpResult>& secondRoundJumps) {
    auto& standings = firstRound.standings;
    const auto finalistCount = firstRound.finalistCount;
    if (finalistCount > standings.size() || secondRoundJumps.size() != finalistCount) {
        throw std::invalid_argument("The second round requires one jump per finalist.");
    }

    for (std::size_t index = 0; index < finalistCount; ++index) {
        auto& result = standings[finalistCount - 1 - index];
        const auto& jump = secondRoundJumps[index];
        if (jump.scoreTenths < 0) {
            throw std::invalid_argument("Jump scores must be non-negative.");
        }
        if (result.jumpScoreTenths > std::numeric_limits<int>::max() - jump.scoreTenths) {
            throw std::overflow_error("The total jump score is too large.");
        }
        result.secondRoundJump = jump;
        result.jumpScoreTenths += jump.scoreTenths;
    }

    // Eliminated athletes keep their first-round order behind all finalists.
    const auto finalistsEnd = standings.begin() + static_cast<std::ptrdiff_t>(finalistCount);
    std::sort(standings.begin(), finalistsEnd, higherJumpScore);
    assignPlaces(standings);
    for (auto& result : standings) {
        result.worldCupPoints = fis::worldCupPointsForPlace(result.place);
    }
}

}

FirstRoundResult runFirstRound(const std::vector<Athlete>& athletes,
                               const std::vector<JumpResult>& firstRoundJumps) {
    FirstRoundResult firstRound;
    rankFirstRound(athletes, firstRoundJumps, firstRound);
    return firstRound;
}

std::vector<CompetitionResult> finishCompetition(
    FirstRoundResult firstRound, const std::vector<JumpResult>& secondRoundJumps) {
    rankFinalRound(firstRound, secondRoundJumps);
    return std::move(firstRound.standings);
}

std::vector<CompetitionResult> simulateCompetition(const std::vector<Athlete>& athletes,
                                                   const Competition& competition,
                                                   std::mt19937& generator) {
    CompetitionWorkspace workspace;
    simulateCompetition(athletes, competition, generator, workspace);
    return std::move(workspace.result.standings);
}

const std::vector<CompetitionResult>& simulateCompetition(const std::vector<Athlete>& athletes,
                                                         const Competition& competition,
                                                         std::mt19937& generator,
                                                         CompetitionWorkspace& workspace) {
    auto& [firstRoundJumps, secondRoundJumps, firstRound] = workspace;
    firstRoundJumps.clear();
    firstRoundJumps.reserve(athletes.size());
    for (const auto& athlete : athletes) {
        firstRoundJumps.push_back(simulateJump(athlete, competition, generator));
    }
    rankFirstRound(athletes, firstRoundJumps, firstRound);

    secondRoundJumps.clear();
    secondRoundJumps.reserve(athletes.size());
    for (std::size_t remaining = firstRound.finalistCount; remaining > 0; --remaining) {
        const auto athleteIndex = firstRound.standings[remaining - 1].athleteIndex;
        secondRoundJumps.push_back(simulateJump(athletes[athleteIndex], competition, generator));
    }
    rankFinalRound(firstRound, secondRoundJumps);
    return firstRound.standings;
}
