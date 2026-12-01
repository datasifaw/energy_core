#include "energicore/power_calculator.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>

namespace energicore
{

double
PowerCalculator::calculateActivePower(double voltage_v, double current_a, double power_factor)
{
    // Reject non-finite electrical values.
    const bool finite_values =
        std::isfinite(voltage_v) && std::isfinite(current_a) && std::isfinite(power_factor);

    // Check the supported consumption-only measurement domain.
    const bool valid_ranges =
        voltage_v >= 0.0 && current_a >= 0.0 && power_factor >= 0.0 && power_factor <= 1.0;

    if (!finite_values || !valid_ranges)
    {
        throw std::invalid_argument("Invalid active power calculation parameters.");
    }

    // A zero input produces zero active power.
    if (voltage_v == 0.0 || current_a == 0.0 || power_factor == 0.0)
    {
        return 0.0;
    }

    // Apply the power factor before the final multiplication.
    const double effective_current_a = current_a * power_factor;

    // Protect the calculation against numerical overflow.
    if (effective_current_a > 1.0 &&
        voltage_v > std::numeric_limits<double>::max() / effective_current_a)
    {
        throw std::overflow_error("Active power calculation overflow.");
    }

    const double active_power_w = voltage_v * effective_current_a;

    if (!std::isfinite(active_power_w))
    {
        throw std::overflow_error("Active power calculation overflow.");
    }

    return active_power_w;
}

} // namespace energicore
