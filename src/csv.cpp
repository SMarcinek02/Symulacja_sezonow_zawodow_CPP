#include "csv.hpp"

#include "fisRules.hpp"
#include "jumpModel.hpp"
#include "monteCarlo.hpp"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <iomanip>
#include <istream>
#include <limits>
#include <locale>
#include <ostream>
#include <stdexcept>
#include <string>
#include <unordered_set>

namespace {

struct CsvRow {
    std::size_t lineNumber{};
    std::vector<std::string> fields;
};

[[noreturn]] void csvError(std::string_view source, std::size_t line, std::string_view message) {
    throw std::runtime_error(std::string(source) + ":" + std::to_string(line) + ": "
                             + std::string(message));
}

std::string_view trim(std::string_view text) {
    const auto first = text.find_first_not_of(" \t\r");
    if (first == std::string_view::npos) {
        return {};
    }
    return text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
}

std::vector<std::string> splitFields(std::string_view text, std::string_view source,
                                     std::size_t lineNumber) {
    std::vector<std::string> fields;
    for (;;) {
        text = trim(text);
        std::string field;
        if (text.starts_with('"')) {
            text.remove_prefix(1);
            for (;;) {
                const auto quote = text.find('"');
                if (quote == std::string_view::npos) {
                    csvError(source, lineNumber, "Unterminated quoted CSV field.");
                }
                field += text.substr(0, quote);
                text.remove_prefix(quote + 1);
                if (!text.starts_with('"')) {
                    break;
                }
                field += '"';
                text.remove_prefix(1);
            }
            text = trim(text);
        } else {
            const auto comma = text.find(',');
            const auto value = trim(text.substr(0, comma));
            if (value.find('"') != std::string_view::npos) {
                csvError(source, lineNumber, "Unexpected quote in CSV field.");
            }
            field = value;
            text = comma == std::string_view::npos ? std::string_view{} : text.substr(comma);
        }
        fields.push_back(field);
        if (text.empty()) {
            return fields;
        }
        if (!text.starts_with(',')) {
            csvError(source, lineNumber, "Expected a comma after a quoted CSV field.");
        }
        text.remove_prefix(1);
    }
}

std::vector<CsvRow> readRows(std::istream& input, std::string_view source) {
    std::vector<CsvRow> rows;
    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(input, line)) {
        ++lineNumber;
        if (lineNumber == 1 && line.starts_with("\xEF\xBB\xBF")) {
            line.erase(0, 3);
        }
        if (!trim(line).empty()) {
            rows.push_back({lineNumber, splitFields(line, source, lineNumber)});
        }
    }
    if (!input.eof() || input.bad()) {
        csvError(source, lineNumber + 1, "Could not read the CSV file.");
    }
    if (rows.size() < 2) {
        csvError(source, 1, "Expected a header and at least one data row.");
    }
    return rows;
}

template<typename Number>
Number parseNumber(std::string_view text, std::string_view source,
                   std::size_t line, std::string_view column) {
    Number value{};
    const auto end = text.data() + text.size();
    const auto [position, error] = std::from_chars(text.data(), end, value);
    if (error != std::errc{} || position != end) {
        csvError(source, line, std::string(column) + " must be a valid number.");
    }
    return value;
}

int readId(const CsvRow& row, std::string_view source, std::unordered_set<int>& ids) {
    const int id = parseNumber<int>(row.fields[0], source, row.lineNumber, "id");
    if (!ids.insert(id).second) {
        csvError(source, row.lineNumber, "Duplicate id " + std::to_string(id) + ".");
    }
    return id;
}

HillType readHillType(std::string_view text, std::string_view source, std::size_t line) {
    if (text == "Normal") {
        return HillType::Normal;
    }
    if (text == "Large") {
        return HillType::Large;
    }
    if (text == "Flying") {
        return HillType::Flying;
    }
    csvError(source, line, "hillType must be Normal, Large or Flying.");
}

bool validDate(std::string_view date) {
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') {
        return false;
    }
    int year{}, month{}, day{};
    const auto isNumber = [](std::string_view text, int& number) {
        if (!std::all_of(text.begin(), text.end(), [](char c) { return c >= '0' && c <= '9'; })) {
            return false;
        }
        return std::from_chars(text.data(), text.data() + text.size(), number).ec == std::errc{};
    };
    if (!isNumber(date.substr(0, 4), year) || !isNumber(date.substr(5, 2), month)
        || !isNumber(date.substr(8, 2), day) || year == 0) {
        return false;
    }
    const std::chrono::year_month_day value{std::chrono::year{year},
        std::chrono::month{static_cast<unsigned>(month)}, std::chrono::day{static_cast<unsigned>(day)}};
    return value.ok();
}

void writeCsvField(std::ostream& output, std::string_view field) {
    if (field.find_first_of(",\"\r\n") == std::string_view::npos) {
        output << field;
        return;
    }
    output << '"';
    for (const char character : field) {
        if (character == '"') {
            output << '"';
        }
        output << character;
    }
    output << '"';
}

}

std::vector<Athlete> readAthletesCsv(std::istream& input, std::string_view source) {
    const auto rows = readRows(input, source);
    const std::vector<std::string> columns{"id", "firstName", "lastName", "nation", "skill", "style"};
    if (rows.front().fields != columns) {
        csvError(source, rows.front().lineNumber, "Expected id,firstName,lastName,nation,skill,style.");
    }

    std::vector<Athlete> athletes;
    std::unordered_set<int> ids;
    for (std::size_t index = 1; index < rows.size(); ++index) {
        const auto& [line, fields] = rows[index];
        if (fields.size() != columns.size()) {
            csvError(source, line, "An athlete must have six columns.");
        }
        if (trim(fields[1]).empty() || trim(fields[2]).empty() || trim(fields[3]).empty()) {
            csvError(source, line, "firstName, lastName and nation are required.");
        }
        const Athlete athlete{
            readId(rows[index], source, ids), fields[1] + " " + fields[2], fields[3],
            parseNumber<double>(fields[4], source, line, "skill"),
            parseNumber<double>(fields[5], source, line, "style")
        };
        try {
            validateAthleteParameters(athlete);
        } catch (const std::invalid_argument& error) {
            csvError(source, line, error.what());
        }
        athletes.push_back(athlete);
    }
    return athletes;
}

std::vector<Competition> readCompetitionsCsv(std::istream& input, std::string_view source) {
    const auto rows = readRows(input, source);
    std::vector<std::string> columns{"id", "date", "venue", "hillType", "kPoint"};
    const auto& header = rows.front().fields;
    const bool hasHillSize = header.size() == 6 && header.back() == "hillSize";
    if (hasHillSize) {
        columns.push_back("hillSize");
    }
    if (header != columns) {
        csvError(source, rows.front().lineNumber, "Expected id,date,venue,hillType,kPoint[,hillSize].");
    }

    std::vector<Competition> calendar;
    std::unordered_set<int> ids;
    for (std::size_t index = 1; index < rows.size(); ++index) {
        const auto& [line, fields] = rows[index];
        if (fields.size() != columns.size()) {
            csvError(source, line, "The competition column count must match the header.");
        }
        if (!validDate(fields[1]) || trim(fields[2]).empty()) {
            csvError(source, line, "A valid YYYY-MM-DD date and a venue are required.");
        }
        Competition competition{
            readId(rows[index], source, ids), fields[1], fields[2],
            readHillType(fields[3], source, line),
            parseNumber<int>(fields[4], source, line, "kPoint")
        };
        if (competition.kPoint <= 0 || 2.5 * competition.kPoint > std::numeric_limits<int>::max()) {
            csvError(source, line, "kPoint is outside the simulated distance range.");
        }
        try {
            fis::pointsPerMeterTenths(competition);
        } catch (const std::invalid_argument& error) {
            csvError(source, line, error.what());
        }
        if (hasHillSize && !trim(fields[5]).empty()) {
            competition.hillSize = parseNumber<int>(fields[5], source, line, "hillSize");
            if (*competition.hillSize < competition.kPoint) {
                csvError(source, line, "hillSize must be at least as large as kPoint.");
            }
        }
        calendar.push_back(competition);
    }
    std::sort(calendar.begin(), calendar.end(), [](const Competition& left, const Competition& right) {
        if (left.date != right.date) {
            return left.date < right.date;
        }
        return left.id < right.id;
    });
    return calendar;
}

void writeMonteCarloCsv(std::ostream& output, const std::vector<Athlete>& athletes,
                        const std::vector<AthleteStatistics>& statistics) {
    output.imbue(std::locale::classic());
    output << "id,name,nation,winProbabilityPercent,podiumProbabilityPercent,"
              "top10ProbabilityPercent,averageWorldCupPoints\n"
           << std::fixed << std::setprecision(6);
    for (const auto& result : statistics) {
        const auto& athlete = athletes.at(result.athleteIndex);
        output << athlete.id << ',';
        writeCsvField(output, athlete.name);
        output << ',';
        writeCsvField(output, athlete.nation);
        output << ',' << 100.0 * result.winProbability
               << ',' << 100.0 * result.podiumProbability
               << ',' << 100.0 * result.top10Probability
               << ',' << result.averageWorldCupPoints << '\n';
    }
}
