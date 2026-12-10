if(NOT DEFINED PROGRAM)
    message(FATAL_ERROR "PROGRAM must name the ordered_contracts test executable")
endif()

if(CHECK_ITERATORS)
    set(scenarios map-foreign-iterator set-foreign-iterator set-foreign-empty-range
        set-foreign-range-first set-foreign-range-last set-iterator-after-swap)
    set(diagnostic "foreign ordered-tree")
else()
    set(scenarios missing-key missing-const-key)
    set(diagnostic "missing key in Map")
endif()

foreach(scenario IN LISTS scenarios)
    execute_process(
        COMMAND "${PROGRAM}" "${scenario}"
        RESULT_VARIABLE result
        OUTPUT_VARIABLE output
        ERROR_VARIABLE error
        TIMEOUT 20)
    if(result STREQUAL "0")
        message(FATAL_ERROR "${scenario}: a violated precondition succeeded")
    endif()
    if(NOT error MATCHES "${diagnostic}")
        message(FATAL_ERROR "${scenario}: expected a contract diagnostic (${result}): ${output}${error}")
    endif()
endforeach()
