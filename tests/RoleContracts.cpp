#include <iostream>
#include <limits>
#include <sim/entities/MotionRules.hpp>
#include <sim/presentation/MotionWorkspaceView.hpp>
#include <stdexcept>
#include <type_traits>

int main()
{
  try
  {
    // Ein Plan kann nicht versehentlich den Beobachtungsport aufrufen.
    static_assert(!std::is_convertible_v<sim::entities::MotionPlan, sim::entities::MotionObservation>);
    const sim::types::EntityRef first{"run-1", {"entity"}};
    const sim::types::EntityRef other{"run-2", {"entity"}};
    if (first == other)
    {
      throw std::runtime_error("Die Laufkennung gehört zur eigenen Identität.");
    }
    sim::entities::MotionState values{{}, -10.0, 90.0, 0.0};
    if (!sim::entities::MotionRules::valid_values(values))
    {
      throw std::runtime_error("Fachwerte ohne künstliche Quellenbindung prüfen.");
    }
    values.altitude_msl_m = std::numeric_limits<double>::quiet_NaN();
    if (sim::entities::MotionRules::valid_values(values))
    {
      throw std::runtime_error("Auch geplante Fachwerte müssen endlich sein.");
    }
    std::cout << "PASS: role contracts and source-independent value validation\n";
    return 0;
  }
  catch (const std::exception& error)
  {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
