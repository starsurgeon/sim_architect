# Separate Programme: die Erweiterungs-Fixture verwendet denselben öffentlichen
# Namen wie Motion, aber ein allein aus JSON ergänztes Feld.
set(schema_fixture_dir "${CMAKE_CURRENT_BINARY_DIR}/schema-fixtures")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/generate_models.py"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/build_schema_fixtures.py"
    "${CMAKE_CURRENT_SOURCE_DIR}/schemas/motion.json")
execute_process(COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/build_schema_fixtures.py" "${schema_fixture_dir}"
    RESULT_VARIABLE schema_fixture_result)
if(NOT schema_fixture_result EQUAL 0)
    message(FATAL_ERROR "Schema-Fixtures konnten nicht erzeugt werden.")
endif()

function(sim_schema_test target folder)
    target_include_directories(${target} BEFORE PRIVATE
        "${folder}"
        "${folder}/libs/sim_entities/include"
        "${folder}/libs/sim_presentation_api/include"
        "${folder}/libs/sim_application/include")
    target_include_directories(${target} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/libs/sim_application/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/libs/sim_application/src")
    target_link_libraries(${target} PRIVATE sim_entities sim_presentation_api sim_state Threads::Threads)
    set_target_properties(${target} PROPERTIES AUTOMOC OFF)
    sim_project_options(${target})
endfunction()

add_executable(sim-schema-extension-tests tests/SchemaExtensionTests.cpp
    "${schema_fixture_dir}/extension/libs/sim_application/src/MotionApplication.cpp")
sim_schema_test(sim-schema-extension-tests "${schema_fixture_dir}/extension")
add_test(NAME schema-field-addition COMMAND sim-schema-extension-tests)
add_executable(sim-scaling-tests tests/ScalingTests.cpp
    "${schema_fixture_dir}/scaling/libs/sim_application/src/Scale10Application.cpp"
    "${schema_fixture_dir}/scaling/libs/sim_application/src/Scale100Application.cpp"
    "${schema_fixture_dir}/scaling/libs/sim_application/src/Scale1000Application.cpp")
sim_schema_test(sim-scaling-tests "${schema_fixture_dir}/scaling")
add_test(NAME schema-scaling COMMAND sim-scaling-tests)
set_tests_properties(schema-field-addition schema-scaling PROPERTIES TIMEOUT 60)
