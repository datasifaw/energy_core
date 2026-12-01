#ifndef ENERGICORE_ELECTRICAL_MEASUREMENT_HPP
#define ENERGICORE_ELECTRICAL_MEASUREMENT_HPP

#include <chrono>

namespace energicore
{

// Represents a single electrical measurement snapshot.
struct ElectricalMeasurement
{
    // RMS voltage in volts.
    double voltage_v{0.0};

    // RMS current in amperes.
    double current_a{0.0};

    // Active power in watts.
    double active_power_w{0.0};

    // Accumulated active energy in kilowatt-hours.
    double energy_kwh{0.0};

    // Power factor for a consumption-only system.
    double power_factor{1.0};

    // Measurement acquisition timestamp.
    std::chrono::system_clock::time_point timestamp{std::chrono::system_clock::now()};

    // Checks whether the measurement contains valid values.
    [[nodiscard]] bool isValid() const noexcept;
};

} // namespace energicore

#endif // ENERGICORE_ELECTRICAL_MEASUREMENT_HPP
