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
file(WRITE "${gen}/beman/free_value_or/config_generated.hpp" "#define BEMAN_FREE_VALUE_OR_USE_MODULES() 0\n")

set(includes
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${gen}"
    "${top}/expected/include"
    "${top}/optional/include"
    "${top}/transcode/include"
    "${top}/typeclass/include"
    # Last: free_value_or vendors older copies of expected and optional.
    "${top}/free_value_or/include")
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

# An executable of static and runtime cases; each case becomes its own test.
function(case_executable exe source)
    add_executable(${exe} ${source})
    target_compile_definitions(${exe} PRIVATE ${ARGN})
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
endfunction()

# Runtime and static cases: one executable per row; each case is its own test.
list(LENGTH rows n)
math(EXPR last "${n} - 1")
foreach(i RANGE 0 ${last} 2)
    math(EXPR j "${i} + 1")
    list(GET rows ${i} row)
    list(GET rows ${j} name)
    set(row_${row} ${name})
    case_executable(wrapper_${row} wrapper/wrapper.cpp ROW=${row})
endforeach()

# Refusals: each case must not compile, and its control, the same call from an
# lvalue, must.  A case is: slug, case name, diagnostic pattern or -, rows.
set(include_flags "")
foreach(d ${includes})
    list(APPEND include_flags "-I${d}")
endforeach()
# One refusal and its control.  name: the test's name; source; defs: macros;
# labels; pattern: the diagnostic that must appear, or - for any failure.
function(refusal_test name source defs labels pattern)
    set(cmd ${CMAKE_CXX_COMPILER} -std=c++26 -fsyntax-only ${defs} ${include_flags} "${source}")
    add_test(NAME "${name}" COMMAND ${cmd})
    if(pattern STREQUAL "-")
        set_tests_properties("${name}" PROPERTIES WILL_FAIL TRUE)
    else()
        set_tests_properties("${name}" PROPERTIES PASS_REGULAR_EXPRESSION "${pattern}")
    endif()
    add_test(NAME "${name}-control" COMMAND ${cmd} -DCONTROL)
    set_tests_properties("${name}" "${name}-control" PROPERTIES LABELS "${labels}")
endfunction()

# An acceptance: a call a rule says the operation accepts from an rvalue.  It
# must compile, and so must its control, the same call from an lvalue.
function(acceptance_test name source defs labels)
    set(cmd ${CMAKE_CXX_COMPILER} -std=c++26 -fsyntax-only ${defs} ${include_flags} "${source}")
    add_test(NAME "${name}" COMMAND ${cmd})
    add_test(NAME "${name}-control" COMMAND ${cmd} -DCONTROL)
    set_tests_properties("${name}" "${name}-control" PROPERTIES LABELS "${labels}")
endfunction()

# An acceptance for each of the wrapper rows named.
function(acceptance slug case)
    foreach(row ${ARGN})
        acceptance_test("${slug}/${row_${row}}/${case}" "${CMAKE_CURRENT_SOURCE_DIR}/refusal/refusal.cpp"
                        "-DROW=${row};-DCASE_${case}" "${slug};${row_${row}};acceptance")
    endforeach()
endfunction()

# A refusal for each of the wrapper rows named.
function(refusal slug case pattern)
    foreach(row ${ARGN})
        set(labels "${slug};${row_${row}};refusal")
        if(row MATCHES "optional")
            list(APPEND labels do-not-repeat)
        endif()
        refusal_test("${slug}/${row_${row}}/${case}" "${CMAKE_CURRENT_SOURCE_DIR}/refusal/refusal.cpp"
                     "-DROW=${row};-DCASE_${case}" "${labels}" "${pattern}")
    endforeach()
endfunction()

set(all_rows beman_optional std_optional expected_value expected_error expected_void_error expected_both unexpected_ref)
set(monadic_rows beman_optional std_optional expected_value expected_error expected_void_error expected_both)
set(and_then_rows beman_optional std_optional expected_value expected_error expected_void_error)

refusal(refusal-form names_deleted "error:[^\n]*deleted" ${all_rows})
refusal(value-result-lender fallback_temporary - ${monadic_rows})
acceptance(value-result-lender transform_handle ${monadic_rows})
acceptance(value-result-lender and_then_handle ${and_then_rows})
acceptance(reference-result-wrapping transform_reference ${monadic_rows})

# free_value_or: the functions, over std::optional and the beman handles.
case_executable(free_value_or free_value_or/runtime.cpp)
function(free_refusal slug case pattern)
    refusal_test("${slug}/free-value-or/${case}" "${CMAKE_CURRENT_SOURCE_DIR}/free_value_or/refusal.cpp"
                 "-DCASE_${case}" "${slug};free-value-or;refusal" "${pattern}")
endfunction()
free_refusal(value-result-lender value_or_fallback -)
free_refusal(value-result-lender or_invoke_fallback -)
free_refusal(value-result-lender or_construct_fallback -)
free_refusal(value-result-lender or_construct_rvalue_owner -)
free_refusal(value-result-lender or_construct_list_rvalue_owner -)
free_refusal(temporary-refusal reference_or_rvalue_owner -)
free_refusal(temporary-refusal reference_or_temporary_fallback -)

# typeclass: the verbs and the instances.
case_executable(typeclass typeclass/runtime.cpp)
function(typeclass_refusal slug case pattern)
    refusal_test("${slug}/typeclass/${case}" "${CMAKE_CURRENT_SOURCE_DIR}/typeclass/refusal.cpp"
                 "-DCASE_${case}" "${slug};typeclass;refusal" "${pattern}")
endfunction()
function(typeclass_acceptance slug case)
    acceptance_test("${slug}/typeclass/${case}" "${CMAKE_CURRENT_SOURCE_DIR}/typeclass/refusal.cpp"
                    "-DCASE_${case}" "${slug};typeclass;acceptance")
endfunction()
typeclass_acceptance(value-result-lender bind_handle)
typeclass_acceptance(value-result-lender fmap_view)
typeclass_acceptance(value-result-lender fmap_handle)

# transcode: the views.
case_executable(transcode transcode/runtime.cpp)
