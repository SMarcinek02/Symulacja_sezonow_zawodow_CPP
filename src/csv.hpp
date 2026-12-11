#pragma once

#include "types.hpp"

#include <iosfwd>
#include <string_view>
#include <vector>

struct AthleteStatistics;

std::vector<Athlete> readAthletesCsv(std::istream& input, std::string_view source);
std::vector<Competition> readCompetitionsCsv(std::istream& input, std::string_view source);
void writeMonteCarloCsv(std::ostream& output, const std::vector<Athlete>& athletes,
                        const std::vector<AthleteStatistics>& statistics);
