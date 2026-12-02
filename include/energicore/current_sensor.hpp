#ifndef ENERGICORE_CURRENT_SENSOR_HPP
#define ENERGICORE_CURRENT_SENSOR_HPP

#include <cstdint>
#include <random>

namespace energicore
{

// Simulates RMS current measurements for a single-phase system.
class CurrentSensor
{
public:
    // Creates a configurable virtual current sensor.
    explicit CurrentSensor(double nominal_current_a = 5.0,
                           double deviation_a = 1.0,
                           std::uint32_t seed = std::random_device{}());

    // Generates a new simulated RMS current measurement.
    [[nodiscard]] double readCurrent();

    // Returns the configured nominal current.
    [[nodiscard]] double getNominalCurrent() const noexcept;

    // Returns the maximum configured current deviation.
    [[nodiscard]] double getDeviation() const noexcept;

private:
    double nominal_current_a_;
    double deviation_a_;

    std::mt19937 generator_;
    std::uniform_real_distribution<double> distribution_;
};

} // namespace energicore

#endif // ENERGICORE_CURRENT_SENSOR_HPP
