#ifndef SIM_QT_BACKEND_PLUGIN_HPP
#define SIM_QT_BACKEND_PLUGIN_HPP
#include <QtPlugin>
#include <sim/source/Backend.hpp>

// Nur diese technische Integrationsschicht kennt Qt-Makros. Das fachliche
// Interface in sim_source_api bleibt gewöhnliches C++17.
#define SIM_BACKEND_FACTORY_IID "org.simarchitect.BackendFactory/1.0"
Q_DECLARE_INTERFACE(sim::source::IBackendFactory, SIM_BACKEND_FACTORY_IID)
#endif
