cmake_minimum_required(VERSION 3.25)
project(sim_backend_step1 VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
option(SIM_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
include(CTest)
include(GNUInstallDirs)
find_package(Threads REQUIRED)

# INTERFACE-Ziele veröffentlichen nur Verträge. Jedes Ziel exportiert sein
# eigenes Include-Verzeichnis, nicht einen gemeinsamen Baum aller Schichten.
foreach(name types source_api plugin_api)
    add_library(sim_${name} INTERFACE)
    add_library(sim::${name} ALIAS sim_${name})
    set_target_properties(sim_${name} PROPERTIES EXPORT_NAME ${name})
    target_include_directories(sim_${name} INTERFACE
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/libs/sim_${name}/include>"
        "$<INSTALL_INTERFACE:include/sim_${name}>")
    install(DIRECTORY libs/sim_${name}/include/ DESTINATION include/sim_${name})
endforeach()
target_compile_features(sim_types INTERFACE cxx_std_17)
target_link_libraries(sim_source_api INTERFACE sim_types)

function(sim_project_options target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
        if(SIM_ENABLE_SANITIZERS)
            target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
            target_link_options(${target} PRIVATE -fsanitize=address,undefined)
        endif()
    endif()
endfunction()

add_library(sim_plugin_host STATIC libs/sim_plugin_host/src/PluginHost.cpp)
add_library(sim::plugin_host ALIAS sim_plugin_host)
set_target_properties(sim_plugin_host PROPERTIES EXPORT_NAME plugin_host)
target_include_directories(sim_plugin_host PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/libs/sim_plugin_host/include>"
    "$<INSTALL_INTERFACE:include/sim_plugin_host>")
target_link_libraries(sim_plugin_host PUBLIC sim_source_api PRIVATE sim_plugin_api Threads::Threads ${CMAKE_DL_LIBS})
sim_project_options(sim_plugin_host)

# MODULE ist eine ladbare Bibliothek. Der Probe-Host wird ausdrücklich NICHT
# gegen das Test-Backend gelinkt: er findet es erst zur Laufzeit über seinen Pfad.
function(sim_backend_module target source)
    add_library(${target} MODULE ${source})
    target_link_libraries(${target} PRIVATE sim_plugin_api)
    target_compile_definitions(${target} PRIVATE SIM_BUILDING_BACKEND)
    set_target_properties(${target} PROPERTIES CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN YES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins")
    sim_project_options(${target})
endfunction()
sim_backend_module(sim_backend_test plugins/test_backend/TestBackend.cpp)
add_executable(sim-backend-probe tools/backend_probe/main.cpp)
target_link_libraries(sim-backend-probe PRIVATE sim_plugin_host)
sim_project_options(sim-backend-probe)

if(BUILD_TESTING)
    # Fehlerhafte Module sind echte ladbare Dateien; so testen wir die Grenze
    # und nicht lediglich eine nachgebaute In-Memory-Factory.
    foreach(mode missing_entry wrong_abi short_table incomplete wrong_message overflow wrong_count old_sequence terminal)
        sim_backend_module(sim_bad_${mode} tests/fixtures/BadPlugin.cpp)
        target_compile_definitions(sim_bad_${mode} PRIVATE SIM_FIXTURE_${mode})
    endforeach()
    add_executable(sim-backend-tests tests/BackendTests.cpp)
    target_link_libraries(sim-backend-tests PRIVATE sim_plugin_host Threads::Threads)
    sim_project_options(sim-backend-tests)
    add_test(NAME backend-contract COMMAND sim-backend-tests
        $<TARGET_FILE:sim_backend_test> $<TARGET_FILE:sim_bad_missing_entry>
        $<TARGET_FILE:sim_bad_wrong_abi> $<TARGET_FILE:sim_bad_short_table>
        $<TARGET_FILE:sim_bad_incomplete> $<TARGET_FILE:sim_bad_wrong_message>
        $<TARGET_FILE:sim_bad_overflow> $<TARGET_FILE:sim_bad_wrong_count>
        $<TARGET_FILE:sim_bad_old_sequence> $<TARGET_FILE:sim_bad_terminal>)
    set_tests_properties(backend-contract PROPERTIES TIMEOUT 20)
    add_executable(sim-c-abi-test tests/CHeaderTest.c)
    target_link_libraries(sim-c-abi-test PRIVATE sim_plugin_api)
    sim_project_options(sim-c-abi-test)
    add_test(NAME c-abi-header COMMAND sim-c-abi-test)
    add_test(NAME backend-probe COMMAND sim-backend-probe --plugin $<TARGET_FILE:sim_backend_test> --polls 3)
    set_tests_properties(backend-probe PROPERTIES PASS_REGULAR_EXPRESSION "final Stopped")
    find_package(Python3 QUIET COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        add_test(NAME architecture COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_layers.py")
    endif()
endif()

install(TARGETS sim_types sim_source_api sim_plugin_api sim_plugin_host EXPORT SimBackendTargets ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(TARGETS sim-backend-probe RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(TARGETS sim_backend_test LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}/sim/plugins RUNTIME DESTINATION ${CMAKE_INSTALL_LIBDIR}/sim/plugins)
install(DIRECTORY libs/sim_plugin_host/include/ DESTINATION include/sim_plugin_host)
install(EXPORT SimBackendTargets NAMESPACE sim:: DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/SimBackend)
include(CMakePackageConfigHelpers)
configure_package_config_file(cmake/SimBackendConfig.cmake.in "${CMAKE_CURRENT_BINARY_DIR}/SimBackendConfig.cmake" INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/SimBackend)
write_basic_package_version_file("${CMAKE_CURRENT_BINARY_DIR}/SimBackendConfigVersion.cmake" COMPATIBILITY SameMajorVersion)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/SimBackendConfig.cmake" "${CMAKE_CURRENT_BINARY_DIR}/SimBackendConfigVersion.cmake" DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/SimBackend)
