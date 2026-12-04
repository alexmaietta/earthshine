include(GoogleTest)

set(EARTHSHINE_UNIT_TESTS
    utest_dataset_embedded
    utest_dataset_parser
    utest_geometry_observer
    utest_integrate_band
    utest_land_fraction_lookup
    utest_model_radiance
    utest_model_validation
    utest_phase_curve
)

foreach(test ${EARTHSHINE_UNIT_TESTS})
    add_executable(${test} unit/${test}.cpp)
    target_link_libraries(${test} PRIVATE earthshine::earthshine GTest::gtest_main
                                          earthshine_warnings)
    target_compile_definitions(${test} PRIVATE EARTHSHINE_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    gtest_discover_tests(
        ${test}
        TEST_PREFIX "${test}." DISCOVERY_MODE PRE_TEST
        PROPERTIES LABELS unit)
endforeach()

if(EARTHSHINE_BUILD_PYTHON)
    add_test(NAME python COMMAND "${Python_EXECUTABLE}" -m pytest -q
                                 "${CMAKE_CURRENT_SOURCE_DIR}/python")
    set_tests_properties(python PROPERTIES ENVIRONMENT "PYTHONPATH=${PROJECT_BINARY_DIR}/python"
                                           LABELS python)
endif()
