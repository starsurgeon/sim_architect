find_package(Qt6 6.11.2 EXACT QUIET COMPONENTS Gui Qml Quick QuickControls2)
if(NOT Qt6Gui_FOUND OR NOT Qt6Qml_FOUND OR NOT Qt6Quick_FOUND OR NOT Qt6QuickControls2_FOUND)
    message(FATAL_ERROR "Qt Quick 6.11.2 fehlt. GUI-Container development-qml/development-sen-qml verwenden; QtCore allein reicht nicht.")
endif()
qt_policy(SET QTP0001 NEW)
qt_add_library(sim_qml_ui STATIC)
add_library(sim::qml_ui ALIAS sim_qml_ui)
set(ui_files
    libs/sim_qml_ui/qml/Main.qml
    libs/sim_qml_ui/qml/MetricCard.qml
    libs/sim_qml_ui/qml/FieldRow.qml
    libs/sim_qml_ui/qml/ScenarioObjectItem.qml
    libs/sim_qml_ui/qml/Ui.js)
foreach(file IN LISTS ui_files)
    get_filename_component(name "${file}" NAME)
    set_source_files_properties("${file}" PROPERTIES QT_RESOURCE_ALIAS "${name}")
endforeach()
qt_add_qml_module(sim_qml_ui URI Sim.Ui VERSION 1.0 CLASS_NAME SimUiPlugin
    OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml/Sim/Ui" RESOURCE_PREFIX /qt/qml QML_FILES ${ui_files})
target_link_libraries(sim_qml_ui PUBLIC Qt6::Quick PRIVATE Qt6::QuickControls2)
# Die QML-Bibliothek kennt nur injizierte Anzeige-/Bedienobjekte. Backend und
# Fachkern werden ausschließlich im Executable zusammengesetzt.
qt_add_executable(sim-studio
    apps/sim_studio/main.cpp apps/sim_studio/DemoSession.cpp apps/sim_studio/DemoSession.hpp
    apps/sim_studio/SmokeTest.cpp apps/sim_studio/SmokeTest.hpp)
target_link_libraries(sim-studio PRIVATE sim_qml_uiplugin sim_qt_presentation
    sim_motion_runtime sim_application sim_catalog_adapter Qt6::Quick Qt6::QuickControls2)
target_compile_definitions(sim-studio PRIVATE SIM_DEMO_PLUGIN_FILE="$<TARGET_FILE_NAME:sim_motion_test>")
sim_project_options(sim-studio)
add_dependencies(sim-studio sim_motion_test)
configure_file(examples/scenario-ui.json share/sim/examples/scenario-ui.json COPYONLY)
install(TARGETS sim-studio RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES examples/scenario-ui.json DESTINATION ${CMAKE_INSTALL_DATADIR}/sim/examples)
if(BUILD_TESTING)
    set(ui_test_environment "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QSG_RENDER_LOOP=basic;QML_DISABLE_DISK_CACHE=1")
    if(WIN32)
        # Die Windows-Offscreen-Plattform verwendet die FreeType-Datenbank
        # und findet Systemschriften nicht über die normale Windows-QPA.
        file(TO_CMAKE_PATH "$ENV{WINDIR}/Fonts" windows_fonts)
        list(APPEND ui_test_environment "QT_QPA_FONTDIR=${windows_fonts}")
    endif()
    foreach(mode normal close failure)
        add_test(NAME qml-${mode} COMMAND sim-studio --test-mode ${mode}
            --snapshot-dir "${CMAKE_BINARY_DIR}/qml-snapshots/${mode}")
        set_tests_properties(qml-${mode} PROPERTIES TIMEOUT 20
            ENVIRONMENT "${ui_test_environment}"
            PASS_REGULAR_EXPRESSION "PASS: QML ${mode}")
    endforeach()
endif()
