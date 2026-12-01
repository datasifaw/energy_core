#include "energicore/electrical_measurement.hpp"

#include <cmath>

namespace energicore
{

bool ElectricalMeasurement::isValid() const noexcept
{
    // Reject non-finite electrical values.
    const bool finite_values = std::isfinite(voltage_v) && std::isfinite(current_a) &&
                               std::isfinite(active_power_w) && std::isfinite(energy_kwh) &&
                               std::isfinite(power_factor);

    // Check the supported consumption-only measurement domain.
    const bool valid_ranges = voltage_v >= 0.0 && current_a >= 0.0 && active_power_w >= 0.0 &&
                              energy_kwh >= 0.0 && power_factor >= 0.0 && power_factor <= 1.0;

    return finite_values && valid_ranges;
}

} // namespace energicore
