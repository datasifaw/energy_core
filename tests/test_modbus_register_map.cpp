#include <gtest/gtest.h>

#include <limits>
#include <stdexcept>

#include "energicore/modbus_register_map.hpp"

namespace
{

using energicore::ElectricalMeasurement;
using energicore::ModbusRegisterMap;

TEST(ModbusRegisterMapTest, VoltageEncoding)
{
    ElectricalMeasurement measurement{};
    measurement.voltage_v = 230.0;

    const auto registers = ModbusRegisterMap::encode(measurement, 1U);

    EXPECT_EQ(registers[0], 0U);
    EXPECT_EQ(registers[1], 23000U);
}

TEST(ModbusRegisterMapTest, CurrentEncoding)
{
    ElectricalMeasurement measurement{};
    measurement.current_a = 5.123;

    const auto registers = ModbusRegisterMap::encode(measurement, 1U);

    EXPECT_EQ(ModbusRegisterMap::decodeUint32(registers[2], registers[3]), 5123U);
}

TEST(ModbusRegisterMapTest, PowerEncoding)
{
    ElectricalMeasurement measurement{};
    measurement.active_power_w = 920.0;

    const auto registers = ModbusRegisterMap::encode(measurement, 1U);

    EXPECT_EQ(ModbusRegisterMap::decodeUint32(registers[4], registers[5]), 92000U);
}

TEST(ModbusRegisterMapTest, EnergyEncoding)
{
    ElectricalMeasurement measurement{};
    measurement.energy_kwh = 1.234567;

    const auto registers = ModbusRegisterMap::encode(measurement, 1U);

    EXPECT_EQ(ModbusRegisterMap::decodeUint32(registers[6], registers[7]), 1234567U);
}

TEST(ModbusRegisterMapTest, PowerFactorEncoding)
{
    ElectricalMeasurement measurement{};
    measurement.power_factor = 0.8;

    const auto registers = ModbusRegisterMap::encode(measurement, 1U);

    EXPECT_EQ(registers[8], 800U);
}

TEST(ModbusRegisterMapTest, SampleCounterWordOrder)
{
    ElectricalMeasurement measurement{};

    const auto registers = ModbusRegisterMap::encode(measurement, 0x12345678U);

    EXPECT_EQ(registers[9], 0x1234U);
    EXPECT_EQ(registers[10], 0x5678U);
    EXPECT_EQ(registers[11], 1U);
}

TEST(ModbusRegisterMapTest, InvalidMeasurementIsRejected)
{
    ElectricalMeasurement measurement{};
    measurement.voltage_v = -230.0;

    EXPECT_THROW(static_cast<void>(ModbusRegisterMap::encode(measurement, 1U)),
                 std::invalid_argument);
}

TEST(ModbusRegisterMapTest, EncodingOverflowIsRejected)
{
    ElectricalMeasurement measurement{};

    measurement.energy_kwh = std::numeric_limits<double>::max();

    EXPECT_THROW(static_cast<void>(ModbusRegisterMap::encode(measurement, 1U)),
                 std::overflow_error);
}

TEST(ModbusRegisterMapTest, MaximumUint32Decoding)
{
    EXPECT_EQ(ModbusRegisterMap::decodeUint32(0xFFFFU, 0xFFFFU),
              std::numeric_limits<std::uint32_t>::max());
}

TEST(ModbusRegisterMapTest, RegisterCount)
{
    ElectricalMeasurement measurement{};

    const auto registers = ModbusRegisterMap::encode(measurement, 1U);

    EXPECT_EQ(registers.size(), 12U);
}

} // namespace
