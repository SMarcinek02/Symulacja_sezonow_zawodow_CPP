#include "season.hpp"

#include "competition.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace {

bool sameSeasonResult(const SeasonResult& left, const SeasonResult& right) {
    return left.worldCupPoints == right.worldCupPoints && left.placeCounts == right.placeCounts;
}

bool higherSeasonResult(const SeasonResult& left, const SeasonResult& right) {
    if (left.worldCupPoints != right.worldCupPoints) {
        return left.worldCupPoints > right.worldCupPoints;
    }
    // Lexicographic order compares wins, second places, third places and so on.
    if (left.placeCounts != right.placeCounts) {
        return left.placeCounts > right.placeCounts;
    }
    return left.athleteId < right.athleteId;
}

void resetStandings(std::vector<SeasonResult>& standings, const std::vector<Athlete>& athletes) {
    standings.resize(athletes.size());
    for (std::size_t index = 0; index < athletes.size(); ++index) {
        auto& athleteResult = standings[index];
        athleteResult.athleteId = athletes[index].id;
        athleteResult.place = 0;
        athleteResult.worldCupPoints = 0;
        athleteResult.athleteIndex = index;
        athleteResult.placeCounts.resize(athletes.size());
        std::fill(athleteResult.placeCounts.begin(), athleteResult.placeCounts.end(), 0);
    }
}

void addCompetitionResults(std::vector<SeasonResult>& standings, std::vector<bool>& seen,
                           const std::vector<CompetitionResult>& resultList) {
    if (resultList.size() != standings.size()) {
        throw std::invalid_argument("Each competition must include the complete roster.");
    }
    seen.assign(standings.size(), false);
    for (const auto& result : resultList) {
        const auto index = result.athleteIndex;
        if (index >= standings.size() || seen[index] || standings[index].athleteId != result.athleteId
            || result.place < 1 || static_cast<std::size_t>(result.place) > standings.size()) {
            throw std::invalid_argument("Invalid athlete or place in competition standings.");
        }
        seen[index] = true;
        standings[index].worldCupPoints += result.worldCupPoints;
        ++standings[index].placeCounts[static_cast<std::size_t>(result.place - 1)];
    }
}

void rankSeason(std::vector<SeasonResult>& standings) {
    std::sort(standings.begin(), standings.end(), higherSeasonResult);
    int place = 0;
    for (std::size_t index = 0; index < standings.size(); ++index) {
        if (index == 0 || !sameSeasonResult(standings[index - 1], standings[index])) {
            place = static_cast<int>(index + 1);
        }
        standings[index].place = place;
    }
}

void runSeason(const std::vector<Athlete>& athletes, const std::vector<Competition>& calendar,
               std::mt19937& generator, SeasonWorkspace& workspace,
               std::vector<std::vector<CompetitionResult>>* history) {
    resetStandings(workspace.standings, athletes);
    for (const auto& competition : calendar) {
        const auto& results = simulateCompetition(athletes, competition, generator,
                                                  workspace.competition);
        addCompetitionResults(workspace.standings, workspace.seenAthletes, results);
        if (history) {
            history->push_back(results);
        }
    }
    rankSeason(workspace.standings);
}

}

std::vector<SeasonResult> classifySeason(
    const std::vector<Athlete>& athletes,
    const std::vector<std::vector<CompetitionResult>>& competitionStandings) {
    std::vector<SeasonResult> standings;
    resetStandings(standings, athletes);
    std::vector<bool> seen;
    for (const auto& resultList : competitionStandings) {
        addCompetitionResults(standings, seen, resultList);
    }
    rankSeason(standings);
    return standings;
}

SeasonSummary simulateSeason(const std::vector<Athlete>& athletes,
                             const std::vector<Competition>& calendar,
                             std::mt19937& generator) {
    SeasonSummary season;
    season.competitionStandings.reserve(calendar.size());
    SeasonWorkspace workspace;
    runSeason(athletes, calendar, generator, workspace, &season.competitionStandings);
    season.standings = std::move(workspace.standings);
    return season;
}

const std::vector<SeasonResult>& simulateSeasonStandings(const std::vector<Athlete>& athletes,
                                                        const std::vector<Competition>& calendar,
                                                        std::mt19937& generator,
                                                        SeasonWorkspace& workspace) {
    runSeason(athletes, calendar, generator, workspace, nullptr);
    return workspace.standings;
}
