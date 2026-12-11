#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

enum class HillType {
    Normal,
    Large,
    Flying
};

struct Athlete {
    int id{};
    std::string name;
    std::string nation;
    double skill{1.0}; // Mean distance as a multiple of K, from 0.80 to 1.20
    double style{16.0}; // Baseline mark from one judge, from 0 to 20 points
};

struct Competition {
    int id{};
    std::string date;
    std::string venue;
    HillType hillType{};
    int kPoint{};
    std::optional<int> hillSize{};
};

struct JumpResult {
    int distanceHalfMeters{};
    int scoreTenths{};
    std::array<int, 5> judgeMarksHalfPoints{};
};

struct CompetitionResult {
    int athleteId{};
    int place{};
    int jumpScoreTenths{};
    int worldCupPoints{};
    JumpResult firstRoundJump;
    std::optional<JumpResult> secondRoundJump;
    std::size_t athleteIndex{}; // Index in the original competition roster
};

struct SeasonResult {
    int athleteId{};
    int place{};
    std::int64_t worldCupPoints{};
    std::size_t athleteIndex{};
    std::vector<std::size_t> placeCounts; // Index 0 counts first places
};
