#ifndef ENERGICORE_POWER_CALCULATOR_HPP
#define ENERGICORE_POWER_CALCULATOR_HPP

namespace energicore
{

// Provides electrical active power calculation utilities.
class PowerCalculator
{
public:
    // Calculates single-phase active power in watts.
    // Throws std::invalid_argument for invalid input values.
    // Throws std::overflow_error for numerical overflow.
    [[nodiscard]] static double
    calculateActivePower(double voltage_v, double current_a, double power_factor);

private:
    // Prevents instantiation of this utility class.
    PowerCalculator() = delete;
};

} // namespace energicore

#endif // ENERGICORE_POWER_CALCULATOR_HPP
