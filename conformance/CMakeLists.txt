# conformance/CMakeLists.txt
# The catalogue's checkable rules, one set of tests instantiated for each wrapper row.
# Configure one build directory per compiler; run.sh does both reference compilers.

cmake_minimum_required(VERSION 3.25)
project(conformance LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
enable_testing()

get_filename_component(top "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)

# The libraries' generated configuration headers; their defaults suffice here.
set(gen "${CMAKE_CURRENT_BINARY_DIR}/gen")
foreach(lib transpose free_value_or expected transcode)
    file(WRITE "${gen}/beman/${lib}/config_generated.hpp" "")
endforeach()
file(WRITE "${gen}/beman/transcode/config_generated.hpp" "#define BEMAN_TRANSCODE_USE_MODULES() 0\n")

set(includes
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${gen}"
    "${top}/expected/include"
    "${top}/optional/include")
set(sanitize -fsanitize=address,undefined -fno-omit-frame-pointer)

# row struct, row name as tests spell it
set(rows
    beman_optional beman-optional
    std_optional std-optional
    expected_value expected-value
    expected_error expected-error
    expected_void_error expected-void-error
    expected_both expected-both
    unexpected_ref unexpected)

# Runtime and static cases: one executable per row; each case is its own test.
set(row_names "")
list(LENGTH rows n)
math(EXPR last "${n} - 1")
foreach(i RANGE 0 ${last} 2)
    math(EXPR j "${i} + 1")
    list(GET rows ${i} row)
    list(GET rows ${j} name)
    list(APPEND row_names ${name})
    set(row_${row} ${name})
    set(exe wrapper_${row})
    add_executable(${exe} wrapper/wrapper.cpp)
    target_compile_definitions(${exe} PRIVATE ROW=${row})
    target_include_directories(${exe} PRIVATE ${includes})
    target_compile_options(${exe} PRIVATE -g ${sanitize})
    target_link_options(${exe} PRIVATE ${sanitize})
    set(listing "${CMAKE_CURRENT_BINARY_DIR}/${exe}_tests.cmake")
    add_custom_command(TARGET ${exe} POST_BUILD
        COMMAND ${exe} --ctest "$<TARGET_FILE:${exe}>" "${listing}"
        VERBATIM)
    set(wrapper "${CMAKE_CURRENT_BINARY_DIR}/${exe}_include.cmake")
    file(WRITE "${wrapper}"
        "if(EXISTS \"${listing}\")\n  include(\"${listing}\")\nelse()\n"
        "  add_test(${exe}_NOT_BUILT ${exe}_NOT_BUILT)\nendif()\n")
    set_property(DIRECTORY APPEND PROPERTY TEST_INCLUDE_FILES "${wrapper}")
endforeach()

# Refusals: each case must not compile, and its control, the same call from an
# lvalue, must.  A case is: slug, case name, diagnostic pattern or -, rows.
set(include_flags "")
foreach(d ${includes})
    list(APPEND include_flags "-I${d}")
endforeach()
function(refusal slug case pattern)
    foreach(row ${ARGN})
        set(name "${slug}/${row_${row}}/${case}")
        set(cmd ${CMAKE_CXX_COMPILER} -std=c++26 -fsyntax-only -DROW=${row} -DCASE_${case}
                ${include_flags} "${CMAKE_CURRENT_SOURCE_DIR}/refusal/refusal.cpp")
        add_test(NAME "${name}" COMMAND ${cmd})
        if(pattern STREQUAL "-")
            set_tests_properties("${name}" PROPERTIES WILL_FAIL TRUE)
        else()
            set_tests_properties("${name}" PROPERTIES PASS_REGULAR_EXPRESSION "${pattern}")
        endif()
        add_test(NAME "${name}-control" COMMAND ${cmd} -DCONTROL)
        set(labels "${slug};${row_${row}};refusal")
        if(row MATCHES "optional")
            list(APPEND labels do-not-repeat)
        endif()
        set_tests_properties("${name}" "${name}-control" PROPERTIES LABELS "${labels}")
    endforeach()
endfunction()

set(all_rows beman_optional std_optional expected_value expected_error expected_void_error expected_both unexpected_ref)
set(monadic_rows beman_optional std_optional expected_value expected_error expected_void_error expected_both)
set(and_then_rows beman_optional std_optional expected_value expected_error expected_void_error)

refusal(refusal-form names_deleted "error:[^\n]*deleted" ${all_rows})
refusal(value-result-lender fallback_temporary - ${monadic_rows})
refusal(value-result-lender transform_handle - ${monadic_rows})
refusal(value-result-lender and_then_handle - ${and_then_rows})
refusal(reference-result-wrapping transform_reference - ${monadic_rows})
