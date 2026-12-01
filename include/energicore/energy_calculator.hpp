#ifndef ENERGICORE_ENERGY_CALCULATOR_HPP
#define ENERGICORE_ENERGY_CALCULATOR_HPP

namespace energicore
{

// Accumulates active electrical energy over time.
class EnergyCalculator
{
public:
    // Creates an energy calculator initialized to zero.
    EnergyCalculator() = default;

    // Integrates active power over the specified time interval.
    // Returns the accumulated energy in kilowatt-hours.
    // Throws std::invalid_argument for invalid input values.
    // Throws std::overflow_error for numerical overflow.
    [[nodiscard]] double update(double active_power_w, double elapsed_seconds);

    // Returns the accumulated energy in kilowatt-hours.
    [[nodiscard]] double getEnergy() const noexcept;

    // Resets the accumulated energy to zero.
    void reset() noexcept;

private:
    double accumulated_energy_kwh_{0.0};
};

} // namespace energicore

#endif // ENERGICORE_ENERGY_CALCULATOR_HPP
