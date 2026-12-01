#ifndef ENERGICORE_VOLTAGE_SENSOR_HPP
#define ENERGICORE_VOLTAGE_SENSOR_HPP

#include <cstdint>
#include <random>

namespace energicore
{

// Simulates RMS voltage measurements for a single-phase system.
class VoltageSensor
{
public:
    // Creates a configurable virtual voltage sensor.
    explicit VoltageSensor(double nominal_voltage_v = 230.0,
                           double deviation_v = 5.0,
                           std::uint32_t seed = std::random_device{}());

    // Generates a new simulated RMS voltage measurement.
    [[nodiscard]] double readVoltage();

    // Returns the configured nominal voltage.
    [[nodiscard]] double getNominalVoltage() const noexcept;

    // Returns the maximum configured voltage deviation.
    [[nodiscard]] double getDeviation() const noexcept;

private:
    double nominal_voltage_v_;
    double deviation_v_;

    std::mt19937 generator_;
    std::uniform_real_distribution<double> distribution_;
};

} // namespace energicore

#endif // ENERGICORE_VOLTAGE_SENSOR_HPP
