execute_process(
    COMMAND "${program}" --seed 42
    RESULT_VARIABLE defaultStatus
    OUTPUT_VARIABLE defaultOutput
    ERROR_VARIABLE defaultError)
execute_process(
    COMMAND "${program}" --seed 42 --simulations 1
    RESULT_VARIABLE singleStatus
    OUTPUT_VARIABLE singleOutput
    ERROR_VARIABLE singleError)
if(NOT defaultStatus EQUAL 0 OR NOT singleStatus EQUAL 0)
    message(FATAL_ERROR "The single-season runs failed. ${defaultError}${singleError}")
endif()
if(NOT defaultOutput STREQUAL singleOutput
   OR NOT singleOutput MATCHES "Competition winners"
   OR NOT singleOutput MATCHES "Overall standings")
    message(FATAL_ERROR "One simulation must print the same detailed season as the default.")
endif()

execute_process(
    COMMAND "${program}" --simulations 2 --seed 42 --output "${outputFile}"
    RESULT_VARIABLE monteCarloStatus
    OUTPUT_VARIABLE monteCarloOutput
    ERROR_VARIABLE monteCarloError)
if(NOT monteCarloStatus EQUAL 0)
    message(FATAL_ERROR "Monte Carlo with CSV export failed. ${monteCarloError}")
endif()
if(NOT monteCarloOutput MATCHES "Athletes: ([0-9]+)" OR monteCarloOutput MATCHES "Competition winners")
    message(FATAL_ERROR "Expected a Monte Carlo summary without individual competition output.")
endif()
string(REGEX MATCH "Athletes: ([0-9]+)" athleteCountMatch "${monteCarloOutput}")
math(EXPR expectedRows "${CMAKE_MATCH_1} + 1")
file(STRINGS "${outputFile}" exportedRows ENCODING UTF-8)
list(LENGTH exportedRows actualRows)
if(NOT actualRows EQUAL expectedRows)
    message(FATAL_ERROR "The CSV must include the header and every athlete.")
endif()

foreach(invalidCount IN ITEMS 0 -1 text 1.5 18446744073709551616)
    execute_process(
        COMMAND "${program}" --simulations "${invalidCount}"
        RESULT_VARIABLE status
        ERROR_VARIABLE error)
    if(NOT status EQUAL 1 OR NOT error MATCHES "simulation count must be")
        message(FATAL_ERROR "Expected a clear error for --simulations ${invalidCount}.")
    endif()
endforeach()

execute_process(
    COMMAND "${program}" --simulations 18446744073709551615
    RESULT_VARIABLE overflowStatus
    ERROR_VARIABLE overflowError)
if(NOT overflowStatus EQUAL 1 OR NOT overflowError MATCHES "64-bit point total")
    message(FATAL_ERROR "Expected an error for a count that would overflow the points total.")
endif()
