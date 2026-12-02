#ifndef ENERGICORE_MODBUS_REGISTER_MAP_HPP
#define ENERGICORE_MODBUS_REGISTER_MAP_HPP

#include <array>
#include <cstddef>
#include <cstdint>

#include "energicore/electrical_measurement.hpp"

namespace energicore
{

// Encodes electrical measurements as Modbus input registers.
class ModbusRegisterMap
{
public:
    static constexpr std::size_t REGISTER_COUNT = 12;

    static constexpr std::size_t VOLTAGE_OFFSET = 0;
    static constexpr std::size_t CURRENT_OFFSET = 2;
    static constexpr std::size_t POWER_OFFSET = 4;
    static constexpr std::size_t ENERGY_OFFSET = 6;
    static constexpr std::size_t POWER_FACTOR_OFFSET = 8;
    static constexpr std::size_t SAMPLE_COUNTER_OFFSET = 9;
    static constexpr std::size_t STATUS_OFFSET = 11;

    using Registers = std::array<std::uint16_t, REGISTER_COUNT>;

    [[nodiscard]] static Registers encode(const ElectricalMeasurement& measurement,
                                          std::uint32_t sample_counter);

    [[nodiscard]] static std::uint32_t decodeUint32(std::uint16_t high_word,
                                                    std::uint16_t low_word) noexcept;

private:
    ModbusRegisterMap() = delete;

    [[nodiscard]] static std::uint32_t scaleValue(double value, double scale);

    static void writeUint32(Registers& registers, std::size_t offset, std::uint32_t value);
};

} // namespace energicore

#endif // ENERGICORE_MODBUS_REGISTER_MAP_HPP
