#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>

#include "energicore/electrical_measurement.hpp"
#include "energicore/voltage_sensor.hpp"
#include "energicore/current_sensor.hpp"
#include "energicore/power_calculator.hpp"
#include "energicore/energy_calculator.hpp"

namespace
{

using energicore::CurrentSensor;
using energicore::ElectricalMeasurement;
using energicore::EnergyCalculator;
using energicore::PowerCalculator;
using energicore::VoltageSensor;

constexpr double TOLERANCE = 1e-9;
constexpr double ENERGY_TOLERANCE = 1e-12;

constexpr double NAN_VALUE = std::numeric_limits<double>::quiet_NaN();

constexpr double INFINITY_VALUE = std::numeric_limits<double>::infinity();

constexpr double MAX_DOUBLE = std::numeric_limits<double>::max();

// ============================================================
// Electrical measurement tests
// ============================================================

TEST(ElectricalMeasurementTest, DefaultMeasurementIsValid)
{
    const ElectricalMeasurement measurement{};

    EXPECT_TRUE(measurement.isValid());
}

TEST(ElectricalMeasurementTest, ValidMeasurementIsAccepted)
{
    ElectricalMeasurement measurement{};

    measurement.voltage_v = 230.0;
    measurement.current_a = 5.0;
    measurement.power_factor = 0.8;
    measurement.active_power_w = 920.0;
    measurement.energy_kwh = 1.5;

    EXPECT_TRUE(measurement.isValid());
}

TEST(ElectricalMeasurementTest, NegativeVoltageIsRejected)
{
    ElectricalMeasurement measurement{};

    measurement.voltage_v = -230.0;

    EXPECT_FALSE(measurement.isValid());
}

TEST(ElectricalMeasurementTest, NegativeCurrentIsRejected)
{
    ElectricalMeasurement measurement{};

    measurement.current_a = -5.0;

    EXPECT_FALSE(measurement.isValid());
}

TEST(ElectricalMeasurementTest, NegativePowerIsRejected)
{
    ElectricalMeasurement measurement{};

    measurement.active_power_w = -100.0;

    EXPECT_FALSE(measurement.isValid());
}

TEST(ElectricalMeasurementTest, NegativeEnergyIsRejected)
{
    ElectricalMeasurement measurement{};

    measurement.energy_kwh = -1.0;

    EXPECT_FALSE(measurement.isValid());
}

TEST(ElectricalMeasurementTest, InvalidPowerFactorIsRejected)
{
    ElectricalMeasurement measurement{};

    measurement.power_factor = 1.5;
    EXPECT_FALSE(measurement.isValid());

    measurement.power_factor = -0.5;
    EXPECT_FALSE(measurement.isValid());
}

TEST(ElectricalMeasurementTest, NonFiniteValuesAreRejected)
{
    ElectricalMeasurement measurement{};

    measurement.voltage_v = NAN_VALUE;
    EXPECT_FALSE(measurement.isValid());

    measurement.voltage_v = 230.0;
    measurement.current_a = INFINITY_VALUE;
    EXPECT_FALSE(measurement.isValid());

    measurement.current_a = 5.0;
    measurement.active_power_w = NAN_VALUE;
    EXPECT_FALSE(measurement.isValid());

    measurement.active_power_w = 920.0;
    measurement.energy_kwh = INFINITY_VALUE;
    EXPECT_FALSE(measurement.isValid());

    measurement.energy_kwh = 0.0;
    measurement.power_factor = NAN_VALUE;
    EXPECT_FALSE(measurement.isValid());
}

// ============================================================
// Voltage sensor tests
// ============================================================

TEST(VoltageSensorTest, DefaultConfiguration)
{
    VoltageSensor sensor{};

    EXPECT_DOUBLE_EQ(sensor.getNominalVoltage(), 230.0);
    EXPECT_DOUBLE_EQ(sensor.getDeviation(), 5.0);
}

TEST(VoltageSensorTest, SamplesRemainWithinRange)
{
    VoltageSensor sensor{230.0, 5.0, 42};

    for (int sample = 0; sample < 1000; ++sample)
    {
        const double voltage = sensor.readVoltage();

        EXPECT_TRUE(std::isfinite(voltage));
        EXPECT_GE(voltage, 225.0);
        EXPECT_LE(voltage, 235.0);
    }
}

TEST(VoltageSensorTest, StableVoltage)
{
    VoltageSensor sensor{230.0, 0.0, 42};

    for (int sample = 0; sample < 100; ++sample)
    {
        EXPECT_DOUBLE_EQ(sensor.readVoltage(), 230.0);
    }
}

TEST(VoltageSensorTest, ReproducibleMeasurements)
{
    VoltageSensor first{230.0, 5.0, 42};
    VoltageSensor second{230.0, 5.0, 42};

    for (int sample = 0; sample < 100; ++sample)
    {
        EXPECT_DOUBLE_EQ(first.readVoltage(), second.readVoltage());
    }
}

TEST(VoltageSensorTest, InvalidConfigurationIsRejected)
{
    EXPECT_THROW((VoltageSensor{-230.0, 5.0, 42}), std::invalid_argument);

    EXPECT_THROW((VoltageSensor{230.0, -5.0, 42}), std::invalid_argument);

    EXPECT_THROW((VoltageSensor{230.0, 300.0, 42}), std::invalid_argument);

    EXPECT_THROW((VoltageSensor{NAN_VALUE, 5.0, 42}), std::invalid_argument);

    EXPECT_THROW((VoltageSensor{230.0, INFINITY_VALUE, 42}), std::invalid_argument);
}

// ============================================================
// Current sensor tests
// ============================================================

TEST(CurrentSensorTest, DefaultConfiguration)
{
    CurrentSensor sensor{};

    EXPECT_DOUBLE_EQ(sensor.getNominalCurrent(), 5.0);
    EXPECT_DOUBLE_EQ(sensor.getDeviation(), 1.0);
}

TEST(CurrentSensorTest, SamplesRemainWithinRange)
{
    CurrentSensor sensor{5.0, 1.0, 42};

    for (int sample = 0; sample < 1000; ++sample)
    {
        const double current = sensor.readCurrent();

        EXPECT_TRUE(std::isfinite(current));
        EXPECT_GE(current, 4.0);
        EXPECT_LE(current, 6.0);
    }
}

TEST(CurrentSensorTest, StableCurrent)
{
    CurrentSensor sensor{5.0, 0.0, 42};

    EXPECT_DOUBLE_EQ(sensor.readCurrent(), 5.0);
}

TEST(CurrentSensorTest, ZeroCurrent)
{
    CurrentSensor sensor{0.0, 0.0, 42};

    EXPECT_DOUBLE_EQ(sensor.readCurrent(), 0.0);
}

TEST(CurrentSensorTest, ReproducibleMeasurements)
{
    CurrentSensor first{5.0, 1.0, 42};
    CurrentSensor second{5.0, 1.0, 42};

    for (int sample = 0; sample < 100; ++sample)
    {
        EXPECT_DOUBLE_EQ(first.readCurrent(), second.readCurrent());
    }
}

TEST(CurrentSensorTest, InvalidConfigurationIsRejected)
{
    EXPECT_THROW((CurrentSensor{-5.0, 1.0, 42}), std::invalid_argument);

    EXPECT_THROW((CurrentSensor{5.0, -1.0, 42}), std::invalid_argument);

    EXPECT_THROW((CurrentSensor{5.0, 6.0, 42}), std::invalid_argument);

    EXPECT_THROW((CurrentSensor{NAN_VALUE, 1.0, 42}), std::invalid_argument);

    EXPECT_THROW((CurrentSensor{5.0, INFINITY_VALUE, 42}), std::invalid_argument);
}

// ============================================================
// Active power calculator tests
// ============================================================

TEST(PowerCalculatorTest, NominalPower)
{
    EXPECT_NEAR(PowerCalculator::calculateActivePower(230.0, 5.0, 0.8), 920.0, TOLERANCE);
}

TEST(PowerCalculatorTest, UnityPowerFactor)
{
    EXPECT_NEAR(PowerCalculator::calculateActivePower(230.0, 5.0, 1.0), 1150.0, TOLERANCE);
}

TEST(PowerCalculatorTest, ZeroVoltage)
{
    EXPECT_DOUBLE_EQ(PowerCalculator::calculateActivePower(0.0, 5.0, 0.8), 0.0);
}

TEST(PowerCalculatorTest, ZeroCurrent)
{
    EXPECT_DOUBLE_EQ(PowerCalculator::calculateActivePower(230.0, 0.0, 0.8), 0.0);
}

TEST(PowerCalculatorTest, ZeroPowerFactor)
{
    EXPECT_DOUBLE_EQ(PowerCalculator::calculateActivePower(230.0, 5.0, 0.0), 0.0);
}

TEST(PowerCalculatorTest, NegativeVoltageIsRejected)
{
    EXPECT_THROW(static_cast<void>(PowerCalculator::calculateActivePower(-230.0, 5.0, 0.8)),
                 std::invalid_argument);
}

TEST(PowerCalculatorTest, NegativeCurrentIsRejected)
{
    EXPECT_THROW(static_cast<void>(PowerCalculator::calculateActivePower(230.0, -5.0, 0.8)),
                 std::invalid_argument);
}

TEST(PowerCalculatorTest, InvalidPowerFactorIsRejected)
{
    EXPECT_THROW(static_cast<void>(PowerCalculator::calculateActivePower(230.0, 5.0, 1.5)),
                 std::invalid_argument);

    EXPECT_THROW(static_cast<void>(PowerCalculator::calculateActivePower(230.0, 5.0, -0.5)),
                 std::invalid_argument);
}

TEST(PowerCalculatorTest, NonFiniteValuesAreRejected)
{
    EXPECT_THROW(static_cast<void>(PowerCalculator::calculateActivePower(NAN_VALUE, 5.0, 0.8)),
                 std::invalid_argument);

    EXPECT_THROW(
        static_cast<void>(PowerCalculator::calculateActivePower(230.0, INFINITY_VALUE, 0.8)),
        std::invalid_argument);

    EXPECT_THROW(static_cast<void>(PowerCalculator::calculateActivePower(230.0, 5.0, NAN_VALUE)),
                 std::invalid_argument);
}

TEST(PowerCalculatorTest, NumericalOverflowIsRejected)
{
    EXPECT_THROW(static_cast<void>(PowerCalculator::calculateActivePower(MAX_DOUBLE, 2.0, 1.0)),
                 std::overflow_error);
}

TEST(PowerCalculatorTest, SimulatedPowerRange)
{
    EXPECT_NEAR(PowerCalculator::calculateActivePower(225.0, 4.0, 0.8), 720.0, TOLERANCE);

    EXPECT_NEAR(PowerCalculator::calculateActivePower(235.0, 6.0, 0.8), 1128.0, TOLERANCE);
}

// ============================================================
// Energy calculator tests
// ============================================================

TEST(EnergyCalculatorTest, InitialEnergyIsZero)
{
    const EnergyCalculator calculator{};

    EXPECT_DOUBLE_EQ(calculator.getEnergy(), 0.0);
}

TEST(EnergyCalculatorTest, OneKilowattHour)
{
    EnergyCalculator calculator{};

    EXPECT_NEAR(calculator.update(1000.0, 3600.0), 1.0, ENERGY_TOLERANCE);
}

TEST(EnergyCalculatorTest, AccumulatedEnergy)
{
    EnergyCalculator calculator{};

    EXPECT_NEAR(calculator.update(1000.0, 3600.0), 1.0, ENERGY_TOLERANCE);

    EXPECT_NEAR(calculator.update(500.0, 3600.0), 1.5, ENERGY_TOLERANCE);
}

TEST(EnergyCalculatorTest, ShortIntervalCalculation)
{
    EnergyCalculator calculator{};

    EXPECT_NEAR(calculator.update(920.0, 1.0), 920.0 / 3600000.0, ENERGY_TOLERANCE);
}

TEST(EnergyCalculatorTest, ZeroPowerPreservesEnergy)
{
    EnergyCalculator calculator{};

    static_cast<void>(calculator.update(1000.0, 3600.0));

    EXPECT_NEAR(calculator.update(0.0, 3600.0), 1.0, ENERGY_TOLERANCE);
}

TEST(EnergyCalculatorTest, ZeroDurationPreservesEnergy)
{
    EnergyCalculator calculator{};

    static_cast<void>(calculator.update(1000.0, 3600.0));

    EXPECT_NEAR(calculator.update(1000.0, 0.0), 1.0, ENERGY_TOLERANCE);
}

TEST(EnergyCalculatorTest, ResetClearsAccumulatedEnergy)
{
    EnergyCalculator calculator{};

    static_cast<void>(calculator.update(1000.0, 3600.0));

    calculator.reset();

    EXPECT_DOUBLE_EQ(calculator.getEnergy(), 0.0);
}

TEST(EnergyCalculatorTest, NegativePowerIsRejected)
{
    EnergyCalculator calculator{};

    EXPECT_THROW(static_cast<void>(calculator.update(-1000.0, 3600.0)), std::invalid_argument);
}

TEST(EnergyCalculatorTest, NegativeDurationIsRejected)
{
    EnergyCalculator calculator{};

    EXPECT_THROW(static_cast<void>(calculator.update(1000.0, -3600.0)), std::invalid_argument);
}

TEST(EnergyCalculatorTest, NonFiniteValuesAreRejected)
{
    EnergyCalculator calculator{};

    EXPECT_THROW(static_cast<void>(calculator.update(NAN_VALUE, 1.0)), std::invalid_argument);

    EXPECT_THROW(static_cast<void>(calculator.update(1000.0, INFINITY_VALUE)),
                 std::invalid_argument);
}

TEST(EnergyCalculatorTest, NumericalOverflowIsRejected)
{
    EnergyCalculator calculator{};

    EXPECT_THROW(static_cast<void>(calculator.update(MAX_DOUBLE, MAX_DOUBLE)), std::overflow_error);
}

TEST(EnergyCalculatorTest, AccumulationOverflowIsRejected)
{
    EnergyCalculator calculator{};

    static_cast<void>(calculator.update(MAX_DOUBLE, 2700000.0));

    const double previous_energy = calculator.getEnergy();

    EXPECT_THROW(static_cast<void>(calculator.update(MAX_DOUBLE, 2700000.0)), std::overflow_error);

    EXPECT_DOUBLE_EQ(calculator.getEnergy(), previous_energy);
}

TEST(EnergyCalculatorTest, StateIsPreservedAfterErrors)
{
    EnergyCalculator calculator{};

    static_cast<void>(calculator.update(1000.0, 3600.0));

    const double previous_energy = calculator.getEnergy();

    EXPECT_THROW(static_cast<void>(calculator.update(-1.0, 1.0)), std::invalid_argument);

    EXPECT_THROW(static_cast<void>(calculator.update(MAX_DOUBLE, MAX_DOUBLE)), std::overflow_error);

    EXPECT_DOUBLE_EQ(calculator.getEnergy(), previous_energy);
}

TEST(EnergyCalculatorTest, IndependentInstances)
{
    EnergyCalculator first{};
    EnergyCalculator second{};

    static_cast<void>(first.update(1000.0, 3600.0));

    EXPECT_NEAR(first.getEnergy(), 1.0, ENERGY_TOLERANCE);

    EXPECT_DOUBLE_EQ(second.getEnergy(), 0.0);
}

TEST(EnergyCalculatorTest, EnergyIsMonotonicallyIncreasing)
{
    EnergyCalculator calculator{};

    double previous_energy = 0.0;

    for (int sample = 0; sample < 1000; ++sample)
    {
        const double current_energy = calculator.update(920.0, 1.0);

        EXPECT_GT(current_energy, previous_energy);

        previous_energy = current_energy;
    }

    EXPECT_NEAR(calculator.getEnergy(), 920.0 * 1000.0 / 3600000.0, ENERGY_TOLERANCE);
}

// ============================================================
// Core component integration tests
// ============================================================

TEST(ElectricalIntegrationTest, CompleteMeasurementPipeline)
{
    VoltageSensor voltage_sensor{230.0, 0.0, 42};
    CurrentSensor current_sensor{5.0, 0.0, 42};
    EnergyCalculator energy_calculator{};

    ElectricalMeasurement measurement{};

    measurement.voltage_v = voltage_sensor.readVoltage();
    measurement.current_a = current_sensor.readCurrent();
    measurement.power_factor = 0.8;

    measurement.active_power_w = PowerCalculator::calculateActivePower(
        measurement.voltage_v, measurement.current_a, measurement.power_factor);

    measurement.energy_kwh = energy_calculator.update(measurement.active_power_w, 3600.0);

    EXPECT_TRUE(measurement.isValid());

    EXPECT_NEAR(measurement.active_power_w, 920.0, TOLERANCE);

    EXPECT_NEAR(measurement.energy_kwh, 0.92, ENERGY_TOLERANCE);
}

TEST(ElectricalIntegrationTest, SimulatedMeasurementsRemainValid)
{
    VoltageSensor voltage_sensor{230.0, 5.0, 42};
    CurrentSensor current_sensor{5.0, 1.0, 43};
    EnergyCalculator energy_calculator{};

    double previous_energy = 0.0;

    for (int sample = 0; sample < 1000; ++sample)
    {
        ElectricalMeasurement measurement{};

        measurement.voltage_v = voltage_sensor.readVoltage();
        measurement.current_a = current_sensor.readCurrent();
        measurement.power_factor = 0.8;

        measurement.active_power_w = PowerCalculator::calculateActivePower(
            measurement.voltage_v, measurement.current_a, measurement.power_factor);

        measurement.energy_kwh = energy_calculator.update(measurement.active_power_w, 1.0);

        EXPECT_TRUE(measurement.isValid());

        EXPECT_GE(measurement.active_power_w, 720.0);
        EXPECT_LE(measurement.active_power_w, 1128.0);

        EXPECT_GT(measurement.energy_kwh, previous_energy);

        previous_energy = measurement.energy_kwh;
    }
}

} // namespace
