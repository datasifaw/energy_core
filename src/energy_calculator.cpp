#include "energicore/energy_calculator.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>

namespace energicore
{

double EnergyCalculator::update(double active_power_w, double elapsed_seconds)
{
    constexpr double WATT_SECONDS_PER_KWH = 3600000.0;

    // Validate the supported consumption-only input domain.
    const bool valid_inputs = std::isfinite(active_power_w) && std::isfinite(elapsed_seconds) &&
                              active_power_w >= 0.0 && elapsed_seconds >= 0.0;

    if (!valid_inputs)
    {
        throw std::invalid_argument("Invalid energy calculation parameters.");
    }

    // No energy is consumed when power or duration is zero.
    if (active_power_w == 0.0 || elapsed_seconds == 0.0)
    {
        return accumulated_energy_kwh_;
    }

    // Convert watts to kilowatt-hours over the elapsed interval.
    const double energy_increment_kwh = (active_power_w / WATT_SECONDS_PER_KWH) * elapsed_seconds;

    // Reject invalid or excessively large energy increments.
    if (!std::isfinite(energy_increment_kwh))
    {
        throw std::overflow_error("Energy calculation overflow.");
    }

    // Protect the accumulated energy against overflow.
    if (energy_increment_kwh > std::numeric_limits<double>::max() - accumulated_energy_kwh_)
    {
        throw std::overflow_error("Accumulated energy overflow.");
    }

    const double updated_energy_kwh = accumulated_energy_kwh_ + energy_increment_kwh;

    if (!std::isfinite(updated_energy_kwh))
    {
        throw std::overflow_error("Accumulated energy overflow.");
    }

    // Update the internal state only after validation.
    accumulated_energy_kwh_ = updated_energy_kwh;

    return accumulated_energy_kwh_;
}

double EnergyCalculator::getEnergy() const noexcept
{
    return accumulated_energy_kwh_;
}

void EnergyCalculator::reset() noexcept
{
    accumulated_energy_kwh_ = 0.0;
}

} // namespace energicore
