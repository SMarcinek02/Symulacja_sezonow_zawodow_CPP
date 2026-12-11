#include "csv.hpp"

#include <exception>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

const std::string athleteHeader = "id,firstName,lastName,nation,skill,style\n";
const std::string calendarHeader = "id,date,venue,hillType,kPoint,hillSize\n";

void expect(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

template<typename Reader>
void expectCsvError(Reader reader, const std::string& csv, std::string_view expected) {
    std::istringstream input(csv);
    try {
        reader(input, "fixture.csv");
    } catch (const std::runtime_error& error) {
        const std::string_view message = error.what();
        expect(message.starts_with("fixture.csv:") && message.contains(expected), error.what());
        return;
    }
    throw std::runtime_error("Expected a CSV error.");
}

void testValidCsv() {
    std::istringstream athletesFile(
        "\xEF\xBB\xBF" "id,firstName,lastName,nation,skill,style\r\n"
        "7,Anna,\"Voss, Jr.\",GER,0.8,20\r\n\r\n"
        "9,Jan,Nowak,POL,1.20,0\r\n");
    const auto athletes = readAthletesCsv(athletesFile, "athletes.csv");
    expect(athletes.size() == 2 && athletes[0].id == 7 && athletes[0].name == "Anna Voss, Jr."
               && athletes[0].nation == "GER" && athletes[0].skill == 0.8 && athletes[0].style == 20
               && athletes[1].skill == 1.20 && athletes[1].style == 0,
           "Valid athlete rows were not decoded correctly.");

    std::istringstream calendarFile(calendarHeader
        + "2,2027-03-19,Planica,Flying,200,240\n"
          "1,2026-11-21,\"Lysgaardsbakken \"\"Main\"\"\",Large,123,\n");
    const auto calendar = readCompetitionsCsv(calendarFile, "competitions.csv");
    expect(calendar.size() == 2 && calendar[0].id == 1 && calendar[0].kPoint == 123
               && !calendar[0].hillSize && calendar[0].venue == "Lysgaardsbakken \"Main\""
               && calendar[1].hillType == HillType::Flying && calendar[1].hillSize == 240,
           "Calendar must be sorted by date and preserve optional hill sizes.");

    std::istringstream noHsFile("id,date,venue,hillType,kPoint\n1,2028-02-29,Lahti,Normal,90\n");
    const auto noHs = readCompetitionsCsv(noHsFile, "withoutHs.csv");
    expect(noHs.size() == 1 && !noHs.front().hillSize, "The hillSize column can be absent.");
}

void testInvalidCsv() {
    expectCsvError(readAthletesCsv, athleteHeader + "1,Jan,Nowak,POL,1.0\n", "six columns");
    expectCsvError(readAthletesCsv, athleteHeader + "id,Jan,Nowak,POL,1.0,17\n", "id must");
    expectCsvError(readAthletesCsv, athleteHeader + "1,Jan,Nowak,POL,1.2x,17\n", "skill must");
    expectCsvError(readAthletesCsv, athleteHeader + "1,Jan,Nowak,POL,1.3,17\n", "Skill must");
    expectCsvError(readAthletesCsv, athleteHeader + "1,Jan,Nowak,POL,1.0,nan\n", "Style must");
    expectCsvError(readAthletesCsv, athleteHeader + "1,Jan,Nowak,POL,1.0,21\n", "Style must");
    expectCsvError(readAthletesCsv, athleteHeader
        + "1,Jan,Nowak,POL,1.0,17\n1,Adam,Nowak,POL,1.0,17\n", "3: Duplicate id 1");
    expectCsvError(readCompetitionsCsv, calendarHeader
        + "1,2027-02-29,Lahti,Normal,90,100\n", "valid YYYY-MM-DD");
    expectCsvError(readCompetitionsCsv, calendarHeader
        + "1,2027-02-14,Lahti,Unknown,90,100\n", "hillType");
    expectCsvError(readCompetitionsCsv, calendarHeader
        + "1,2027-02-14,Lahti,Normal,0,100\n", "kPoint");
    expectCsvError(readCompetitionsCsv, calendarHeader
        + "1,2027-02-14,Lahti,Flying,90,100\n", "unsupported");
    expectCsvError(readCompetitionsCsv, calendarHeader
        + "1,2027-02-14,Lahti,Normal,90,80\n", "hillSize");
    expectCsvError(readCompetitionsCsv, calendarHeader
        + "1,2027-02-14,\"Lahti,Normal,90,100\n", "Unterminated");
    expectCsvError(readCompetitionsCsv, calendarHeader
        + "1,2027-02-14,Lahti,Normal,90,100\n1,2027-02-15,Lahti,Normal,90,100\n", "Duplicate id");
}

} // namespace

int main() {
    try {
        testValidCsv();
        testInvalidCsv();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    std::cout << "Verified CSV parsing, chronological order and input validation.\n";
}
