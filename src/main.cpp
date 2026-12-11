#include "csv.hpp"
#include "monteCarlo.hpp"
#include "season.hpp"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

struct Options {
    std::string athletesPath{"data/athletes.csv"};
    std::string competitionsPath{"data/competitions.csv"};
    std::optional<std::string> outputPath;
    std::uint32_t seed{42};
    std::uint64_t simulations{1};
    bool help{};
};

Options parseOptions(int argc, char* argv[]) {
    Options options;
    for (int index = 1; index < argc; ++index) {
        const std::string_view option = argv[index];
        if (option == "--help") {
            options.help = true;
            return options;
        }
        if (option != "--athletes" && option != "--competitions" && option != "--seed"
            && option != "--simulations" && option != "--output") {
            throw std::invalid_argument("Unknown option " + std::string(option) + ".");
        }
        if (index + 1 == argc || std::string_view(argv[index + 1]).starts_with("--")) {
            throw std::invalid_argument("Missing value for " + std::string(option) + ".");
        }
        const std::string_view value = argv[++index];
        if (option == "--athletes") {
            options.athletesPath = value;
        } else if (option == "--competitions") {
            options.competitionsPath = value;
        } else if (option == "--output") {
            if (value.empty()) {
                throw std::invalid_argument("The output file path must not be empty.");
            }
            options.outputPath = value;
        } else if (option == "--seed") {
            const auto end = value.data() + value.size();
            const auto [position, error] = std::from_chars(value.data(), end, options.seed);
            if (error != std::errc{} || position != end) {
                throw std::invalid_argument("The seed must be an unsigned 32-bit integer.");
            }
        } else {
            const auto end = value.data() + value.size();
            const auto [position, error] = std::from_chars(value.data(), end, options.simulations);
            if (error != std::errc{} || position != end || options.simulations == 0) {
                throw std::invalid_argument("The simulation count must be a positive 64-bit integer.");
            }
        }
    }
    return options;
}

std::ifstream openCsv(const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Could not open CSV file " + path + ".");
    }
    return input;
}

void validateOutputPath(const Options& options) {
    if (!options.outputPath) {
        return;
    }
    if (options.simulations == 1) {
        throw std::invalid_argument("--output requires more than one simulation.");
    }

    const std::filesystem::path outputPath = *options.outputPath;
    if (std::filesystem::exists(outputPath)
        && (std::filesystem::equivalent(outputPath, options.athletesPath)
            || std::filesystem::equivalent(outputPath, options.competitionsPath))) {
        throw std::invalid_argument("The output file must be different from the input CSV files.");
    }
}

void printSeason(const std::vector<Athlete>& athletes, const std::vector<Competition>& calendar,
                 const SeasonSummary& season, std::uint32_t seed) {
    const auto firstYear = calendar.front().date.substr(0, 4);
    const auto lastYear = calendar.back().date.substr(0, 4);
    std::cout << "World Cup season " << firstYear;
    if (firstYear != lastYear) {
        std::cout << '/' << lastYear;
    }
    std::cout << " (simulation)\n"
              << "Competitions: " << calendar.size() << " | Athletes: " << athletes.size()
              << " | Seed: " << seed << "\n\nCompetition winners\n"
              << std::fixed << std::setprecision(1);
    for (std::size_t index = 0; index < calendar.size(); ++index) {
        const auto& competition = calendar[index];
        std::cout << competition.date << "  " << competition.venue << "  ";
        bool first = true;
        for (const auto& result : season.competitionStandings[index]) {
            if (result.place != 1) {
                break;
            }
            if (!first) {
                std::cout << " / ";
            }
            std::cout << athletes[result.athleteIndex].name << " ("
                      << result.jumpScoreTenths / 10.0 << " jump pts, "
                      << result.worldCupPoints << " WC pts)";
            first = false;
        }
        std::cout << '\n';
    }

    std::cout << "\nOverall winner(s): ";
    bool first = true;
    for (const auto& result : season.standings) {
        if (result.place != 1) {
            break;
        }
        if (!first) {
            std::cout << " / ";
        }
        std::cout << athletes[result.athleteIndex].name;
        first = false;
    }

    std::cout << "\n\nOverall standings\n"
              << std::right << std::setw(5) << "Place" << "  " << std::left
              << std::setw(23) << "Athlete" << std::setw(9) << "Nation" << std::right
              << std::setw(10) << "WC points" << std::setw(8) << "Wins"
              << std::setw(9) << "Podiums" << '\n';
    for (const auto& result : season.standings) {
        const auto& athlete = athletes[result.athleteIndex];
        const auto podiumPlaces = std::min<std::size_t>(3, result.placeCounts.size());
        const auto podiums = std::accumulate(result.placeCounts.begin(),
            result.placeCounts.begin() + static_cast<std::ptrdiff_t>(podiumPlaces), std::size_t{0});
        std::cout << std::right << std::setw(5) << result.place << "  " << std::left
                  << std::setw(23) << athlete.name << std::setw(9) << athlete.nation
                  << std::right << std::setw(10) << result.worldCupPoints
                  << std::setw(8) << result.placeCounts.front() << std::setw(9) << podiums << '\n';
    }
}

void printMonteCarlo(const std::vector<Athlete>& athletes,
                    const std::vector<AthleteStatistics>& statistics,
                    std::size_t competitionCount, const Options& options, double seconds) {
    std::cout << "Monte Carlo season statistics\n"
              << "Seasons: " << options.simulations << " | Competitions per season: "
              << competitionCount << " | Athletes: " << athletes.size()
              << " | Seed: " << options.seed << '\n'
              << std::fixed << std::setprecision(4)
              << "Simulation time: " << seconds << " s\n\n"
              << std::left << std::setw(24) << "Athlete" << std::setw(8) << "Nation"
              << std::right << std::setw(12) << "Win (%)" << std::setw(13) << "Podium (%)"
              << std::setw(13) << "TOP 10 (%)" << std::setw(17) << "Mean WC points" << '\n';

    const auto rowCount = std::min<std::size_t>(10, statistics.size());
    for (std::size_t index = 0; index < rowCount; ++index) {
        const auto& result = statistics[index];
        const auto& athlete = athletes[result.athleteIndex];
        std::cout << std::left << std::setw(24) << athlete.name << std::setw(8) << athlete.nation
                  << std::right << std::setprecision(4)
                  << std::setw(12) << 100.0 * result.winProbability
                  << std::setw(13) << 100.0 * result.podiumProbability
                  << std::setw(13) << 100.0 * result.top10Probability
                  << std::setw(17) << std::setprecision(2) << result.averageWorldCupPoints << '\n';
    }
}

}

int main(int argc, char* argv[]) {
    try {
        const auto options = parseOptions(argc, argv);
        if (options.help) {
            std::cout << "Usage: ski_jump_sim [--athletes PATH] [--competitions PATH] [--seed N]\n"
                      << "                    [--simulations N] [--output PATH] [--help]\n"
                      << "  --athletes PATH       Athlete CSV (default: data/athletes.csv)\n"
                      << "  --competitions PATH   Calendar CSV (default: data/competitions.csv)\n"
                      << "  --seed N              Random seed (default: 42)\n"
                      << "  --simulations N       Seasons to simulate (default: 1)\n"
                      << "  --output PATH         Export all statistics to CSV for Monte Carlo runs\n"
                      << "  --help                Show this help\n";
            return 0;
        }

        auto athletesFile = openCsv(options.athletesPath);
        auto competitionsFile = openCsv(options.competitionsPath);
        validateOutputPath(options);
        const auto athletes = readAthletesCsv(athletesFile, options.athletesPath);
        const auto calendar = readCompetitionsCsv(competitionsFile, options.competitionsPath);
        std::mt19937 generator{options.seed};
        if (options.simulations == 1) {
            const auto season = simulateSeason(athletes, calendar, generator);
            printSeason(athletes, calendar, season, options.seed);
            return 0;
        }

        const auto started = std::chrono::steady_clock::now();
        const auto statistics = simulateMonteCarlo(athletes, calendar, options.simulations, generator);
        const std::chrono::duration<double> elapsed = std::chrono::steady_clock::now() - started;
        if (options.outputPath) {
            std::ofstream output(*options.outputPath);
            if (!output) {
                throw std::runtime_error("Could not open output CSV file " + *options.outputPath + ".");
            }
            writeMonteCarloCsv(output, athletes, statistics);
            output.close();
            if (!output) {
                throw std::runtime_error("Could not finish writing CSV file " + *options.outputPath + ".");
            }
        }
        printMonteCarlo(athletes, statistics, calendar.size(), options, elapsed.count());
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
