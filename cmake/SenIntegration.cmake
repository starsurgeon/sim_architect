# SEN ist eine optionale Integrationsabhängigkeit. Öffentliche Fachbibliotheken
# bekommen weder SEN-Includes noch SEN-Link-Abhängigkeiten.
find_package(sen 0.7.1 EXACT CONFIG REQUIRED)
add_library(sim_sen_demo_api INTERFACE)
target_include_directories(sim_sen_demo_api INTERFACE libs/sim_sen_demo_adapter/include)
target_link_libraries(sim_sen_demo_api INTERFACE sim_entities)
add_library(sim_sen_demo_adapter STATIC libs/sim_sen_demo_adapter/src/Fixture.cpp)
set_target_properties(sim_sen_demo_adapter PROPERTIES AUTOMOC OFF POSITION_INDEPENDENT_CODE ON)
target_link_libraries(sim_sen_demo_adapter PUBLIC sim_sen_demo_api PRIVATE sen::kernel)
sen_generate_cpp(TARGET sim_sen_demo_adapter
    BASE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/libs/sim_sen_demo_adapter/model"
    STL_FILES "${CMAKE_CURRENT_SOURCE_DIR}/libs/sim_sen_demo_adapter/model/demo_motion.stl")
# Upstream macht generierte Header standardmäßig PUBLIC. Für unseren Adapter
# sind sie ein privates Implementierungsdetail und werden nicht weitergereicht.
set_property(TARGET sim_sen_demo_adapter PROPERTY INTERFACE_INCLUDE_DIRECTORIES "")
sim_project_options(sim_sen_demo_adapter)

add_library(sim_sen_demo_plugin MODULE plugins/sen_demo/Plugin.cpp)
target_link_libraries(sim_sen_demo_plugin PRIVATE sim_sen_demo_adapter Qt6::Core)
set_target_properties(sim_sen_demo_plugin PROPERTIES AUTOMOC ON
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins")
sim_project_options(sim_sen_demo_plugin)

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
endif()
