#include "fisRules.hpp"

#include <array>
#include <iostream>
#include <limits>

int main() {
    constexpr std::array expectedPoints{
        100, 80, 60, 50, 45, 40, 36, 32, 29, 26,
         24, 22, 20, 18, 16, 15, 14, 13, 12, 11,
         10,  9,  8,  7,  6,  5,  4,  3,  2,  1
    };
    constexpr std::array unscoredPlaces{
        std::numeric_limits<int>::min(), -1, 0, 31, 50,
        std::numeric_limits<int>::max()
    };

    int place = 1;
    for (const int expected : expectedPoints) {
        const int actual = fis::worldCupPointsForPlace(place);
        if (actual != expected) {
            std::cerr << "Place " << place << ": expected " << expected
                      << " points, got " << actual << '\n';
            return 1;
        }
        ++place;
    }

    for (const int unscoredPlace : unscoredPlaces) {
        const int actual = fis::worldCupPointsForPlace(unscoredPlace);
        if (actual != 0) {
            std::cerr << "Place " << unscoredPlace
                      << ": expected 0 points, got " << actual << '\n';
            return 1;
        }
    }

    std::cout << "Verified " << expectedPoints.size() << " scoring places and "
              << unscoredPlaces.size() << " out-of-range values.\n";
}
