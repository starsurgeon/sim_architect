#ifndef SIM_SEN_DEMO_PLUGIN_API_HPP
#define SIM_SEN_DEMO_PLUGIN_API_HPP
#include <QObject>
#include <sim/sen_demo/Fixture.hpp>

// Qt-Registrierung getrennt vom eigenen C++-Port. Diese Test-IID ist kein
// produktiver Backend-Vertrag und wird vom normalen Backend-Loader nicht gewählt.
Q_DECLARE_INTERFACE(sim::sen_demo::IMotionFixture, "org.simarchitect.tests.MotionFixture/1.0")
#endif
