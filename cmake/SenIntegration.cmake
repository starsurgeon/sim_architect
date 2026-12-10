# SEN ist eine optionale Integrationsabhängigkeit. Öffentliche Fachbibliotheken
# bekommen weder SEN-Includes noch SEN-Link-Abhängigkeiten.
find_package(sen 0.7.1 EXACT CONFIG REQUIRED)
add_library(sim_sen_demo_api INTERFACE)
target_include_directories(sim_sen_demo_api INTERFACE libs/sim_sen_demo_adapter/include)
target_link_libraries(sim_sen_demo_api INTERFACE sim_entities)
# Das instabile Testprotokoll ist ein gemeinsames privates Detail von Reader und
# Testquelle. Es wird nicht durch öffentliche Fachbibliotheken weitergereicht.
add_library(sim_sen_demo_model STATIC)
set_target_properties(sim_sen_demo_model PROPERTIES AUTOMOC OFF POSITION_INDEPENDENT_CODE ON)
target_link_libraries(sim_sen_demo_model PRIVATE sen::kernel)
sen_generate_cpp(TARGET sim_sen_demo_model
    BASE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/libs/sim_sen_demo_adapter/model"
    STL_FILES "${CMAKE_CURRENT_SOURCE_DIR}/libs/sim_sen_demo_adapter/model/demo_motion.stl")
sim_project_options(sim_sen_demo_model)

# Der Reader beobachtet SEN ausschließlich. Er enthält weder Testsimulation
# noch TestKernel und hängt von keiner Test-/Pluginbibliothek ab.
add_library(sim_sen_demo_adapter STATIC libs/sim_sen_demo_adapter/src/MotionReader.cpp)
set_target_properties(sim_sen_demo_adapter PROPERTIES AUTOMOC OFF POSITION_INDEPENDENT_CODE ON)
target_link_libraries(sim_sen_demo_adapter PUBLIC sim_sen_demo_api PRIVATE sim_sen_demo_model sen::kernel)
sim_project_options(sim_sen_demo_adapter)

# Nur die Fixture setzt Reader, erzeugende Testquelle und endlichen TestKernel
# zusammen. Diese Testbibliothek ist kein installierter Produktadapter.
add_library(sim_sen_demo_fixture STATIC tests/support/sen_motion/Fixture.cpp
    tests/support/sen_motion/ScenarioProducer.cpp)
set_target_properties(sim_sen_demo_fixture PROPERTIES AUTOMOC OFF POSITION_INDEPENDENT_CODE ON)
target_include_directories(sim_sen_demo_fixture PRIVATE libs/sim_sen_demo_adapter/src)
target_link_libraries(sim_sen_demo_fixture PUBLIC sim_sen_demo_api
    PRIVATE sim_sen_demo_adapter sim_sen_demo_model sen::kernel)
sim_project_options(sim_sen_demo_fixture)

add_library(sim_sen_demo_plugin MODULE plugins/sen_demo/Plugin.cpp)
target_link_libraries(sim_sen_demo_plugin PRIVATE sim_sen_demo_fixture Qt6::Core)
set_target_properties(sim_sen_demo_plugin PROPERTIES AUTOMOC ON
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins")
sim_project_options(sim_sen_demo_plugin)

add_library(sim_sen_multibus_plugin MODULE plugins/sen_multibus/Plugin.cpp)
target_include_directories(sim_sen_multibus_plugin PRIVATE plugins/sen_demo)
target_link_libraries(sim_sen_multibus_plugin PRIVATE sim_sen_demo_fixture Qt6::Core)
set_target_properties(sim_sen_multibus_plugin PROPERTIES AUTOMOC ON
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins")
sim_project_options(sim_sen_multibus_plugin)

# Derselbe endliche SEN-Test nun hinter der regulären Factory/Session-Grenze.
add_library(sim_sen_session_plugin MODULE plugins/sen_session/Plugin.cpp)
target_link_libraries(sim_sen_session_plugin PRIVATE sim_sen_demo_fixture sim_qt_plugin_api)
set_target_properties(sim_sen_session_plugin PROPERTIES AUTOMOC ON
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins")
sim_project_options(sim_sen_session_plugin)
add_executable(sim-sen-session-probe tools/sen_session_probe/main.cpp)
target_include_directories(sim-sen-session-probe PRIVATE tools/sen_motion_probe)
set_target_properties(sim-sen-session-probe PROPERTIES AUTOMOC OFF)
target_link_libraries(sim-sen-session-probe PRIVATE sim_motion_runtime sim_application)
sim_project_options(sim-sen-session-probe)

add_executable(sim-sen-motion-probe tools/sen_motion_probe/main.cpp)
set_target_properties(sim-sen-motion-probe PROPERTIES AUTOMOC OFF)
target_include_directories(sim-sen-motion-probe PRIVATE libs/sim_qt_runtime/src
    plugins/sen_demo)
target_link_libraries(sim-sen-motion-probe PRIVATE sim_application sim_sen_demo_api Qt6::Core Threads::Threads)
sim_project_options(sim-sen-motion-probe)
if(BUILD_TESTING)
    add_test(NAME sen-motion-integration COMMAND sim-sen-motion-probe $<TARGET_FILE:sim_sen_demo_plugin>)
    set_tests_properties(sen-motion-integration PROPERTIES TIMEOUT 30
        PASS_REGULAR_EXPRESSION "PASS: embedded SEN discovery/update/removal")
    add_test(NAME sen-multibus-integration COMMAND sim-sen-motion-probe
        $<TARGET_FILE:sim_sen_multibus_plugin> --multibus)
    set_tests_properties(sen-multibus-integration PROPERTIES TIMEOUT 30
        PASS_REGULAR_EXPRESSION "PASS: embedded SEN multibus isolation/source loss")
    add_test(NAME sen-session-integration COMMAND sim-sen-session-probe $<TARGET_FILE:sim_sen_session_plugin>)
    set_tests_properties(sen-session-integration PROPERTIES TIMEOUT 30
        PASS_REGULAR_EXPRESSION "PASS: SEN through regular backend session")
endif()
