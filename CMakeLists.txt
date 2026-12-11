cmake_minimum_required(VERSION 3.24)

project(SkiJumpSim LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(fisRules STATIC src/fisRules.cpp)
target_include_directories(fisRules PUBLIC src)

add_library(jumpModel STATIC src/jumpModel.cpp)
target_include_directories(jumpModel PUBLIC src)
target_link_libraries(jumpModel PRIVATE fisRules)

add_library(competition STATIC src/competition.cpp)
target_include_directories(competition PUBLIC src)
target_link_libraries(competition PRIVATE fisRules jumpModel)

add_library(csv STATIC src/csv.cpp)
target_include_directories(csv PUBLIC src)
target_link_libraries(csv PRIVATE fisRules jumpModel)

add_library(season STATIC src/season.cpp)
target_include_directories(season PUBLIC src)
target_link_libraries(season PRIVATE competition)

add_library(monteCarlo STATIC src/monteCarlo.cpp)
target_include_directories(monteCarlo PUBLIC src)
target_link_libraries(monteCarlo PRIVATE season fisRules)

add_executable(ski_jump_sim src/main.cpp)
target_link_libraries(ski_jump_sim PRIVATE csv season monteCarlo)

include(CTest)
if(BUILD_TESTING)
    add_executable(simulationTests tests/simulationTests.cpp)
    target_link_libraries(simulationTests PRIVATE fisRules)
    add_test(NAME worldCupPoints COMMAND simulationTests)

    add_executable(competitionTests tests/competitionTests.cpp)
    target_link_libraries(competitionTests PRIVATE competition)
    add_test(NAME individualCompetition COMMAND competitionTests)

    add_executable(jumpModelTests tests/jumpModelTests.cpp)
    target_link_libraries(jumpModelTests PRIVATE competition jumpModel fisRules)
    add_test(NAME randomJumpModel COMMAND jumpModelTests)

    add_executable(csvTests tests/csvTests.cpp)
    target_link_libraries(csvTests PRIVATE csv)
    add_test(NAME csvInput COMMAND csvTests)

    add_executable(seasonTests tests/seasonTests.cpp)
    target_link_libraries(seasonTests PRIVATE season competition fisRules)
    add_test(NAME worldCupSeason COMMAND seasonTests)

    add_test(NAME seasonDemo COMMAND ski_jump_sim --seed 42)
    set_tests_properties(seasonDemo PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

    add_executable(monteCarloTests tests/monteCarloTests.cpp)
    target_link_libraries(monteCarloTests PRIVATE monteCarlo season csv fisRules)
    add_test(NAME monteCarloStatistics COMMAND monteCarloTests)

    add_test(NAME monteCarloCommandLine
             COMMAND "${CMAKE_COMMAND}" "-Dprogram=$<TARGET_FILE:ski_jump_sim>"
                     "-DoutputFile=${CMAKE_CURRENT_BINARY_DIR}/monte_carlo_test.csv"
                     -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/monteCarloCli.cmake")
    set_tests_properties(monteCarloCommandLine PROPERTIES
                         WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" TIMEOUT 20)
endif()
