#include "energicore/modbus_register_map.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>

namespace energicore
{

std::uint32_t ModbusRegisterMap::scaleValue(double value, double scale)
{
    if (!std::isfinite(value) || value < 0.0)
    {
        throw std::invalid_argument("Invalid Modbus measurement value.");
    }

    const double scaled_value = std::round(value * scale);

    if (!std::isfinite(scaled_value) ||
        scaled_value > static_cast<double>(std::numeric_limits<std::uint32_t>::max()))
    {
        throw std::overflow_error("Modbus register encoding overflow.");
    }

    return static_cast<std::uint32_t>(scaled_value);
}

void ModbusRegisterMap::writeUint32(Registers& registers, std::size_t offset, std::uint32_t value)
{
    registers.at(offset) = static_cast<std::uint16_t>(value >> 16U);

    registers.at(offset + 1U) = static_cast<std::uint16_t>(value & 0xFFFFU);
}

std::uint32_t ModbusRegisterMap::decodeUint32(std::uint16_t high_word,
                                              std::uint16_t low_word) noexcept
{
    return (static_cast<std::uint32_t>(high_word) << 16U) | static_cast<std::uint32_t>(low_word);
}

ModbusRegisterMap::Registers ModbusRegisterMap::encode(const ElectricalMeasurement& measurement,
                                                       std::uint32_t sample_counter)
{
    if (!measurement.isValid())
    {
        throw std::invalid_argument("Cannot encode invalid electrical measurement.");
    }

    Registers registers{};

    writeUint32(registers, VOLTAGE_OFFSET, scaleValue(measurement.voltage_v, 100.0));

    writeUint32(registers, CURRENT_OFFSET, scaleValue(measurement.current_a, 1000.0));

    writeUint32(registers, POWER_OFFSET, scaleValue(measurement.active_power_w, 100.0));

    writeUint32(registers, ENERGY_OFFSET, scaleValue(measurement.energy_kwh, 1000000.0));

    registers[POWER_FACTOR_OFFSET] =
        static_cast<std::uint16_t>(scaleValue(measurement.power_factor, 1000.0));

    writeUint32(registers, SAMPLE_COUNTER_OFFSET, sample_counter);

    registers[STATUS_OFFSET] = 1U;

    return registers;
}

} // namespace energicore
