#include <cstdlib>
#include <exception>
#include <iomanip>
#include <iostream>

#include "energicore/version.hpp"
#include "energicore/electrical_measurement.hpp"
#include "energicore/voltage_sensor.hpp"
#include "energicore/current_sensor.hpp"
#include "energicore/power_calculator.hpp"

int main()
{
    std::cout << "========================================\n";
    std::cout << energicore::APPLICATION_NAME << '\n';
    std::cout << "Embedded Linux Energy Monitoring Platform\n";
    std::cout << "Version: " << energicore::APPLICATION_VERSION << '\n';
    std::cout << "========================================\n";

    std::cout << "[INFO] Application initialization started.\n";

    try
    {
        constexpr double POWER_FACTOR = 0.8;
        constexpr int SAMPLE_COUNT = 10;

        energicore::VoltageSensor voltage_sensor{230.0, 5.0};
        energicore::CurrentSensor current_sensor{5.0, 1.0};

        std::cout << "[INFO] Application initialized successfully.\n";

        std::cout << "[INFO] Voltage sensor initialized.\n";
        std::cout << "[INFO] Nominal voltage: " << voltage_sensor.getNominalVoltage() << " V\n";

        std::cout << "[INFO] Voltage deviation: +/- " << voltage_sensor.getDeviation() << " V\n";

        std::cout << "[INFO] Current sensor initialized.\n";
        std::cout << "[INFO] Nominal current: " << current_sensor.getNominalCurrent() << " A\n";

        std::cout << "[INFO] Current deviation: +/- " << current_sensor.getDeviation() << " A\n";

        std::cout << "[INFO] Power calculator ready.\n";
        std::cout << "[INFO] Power factor: " << POWER_FACTOR << '\n';

        std::cout << std::fixed << std::setprecision(2);

        for (int sample = 1; sample <= SAMPLE_COUNT; ++sample)
        {
            energicore::ElectricalMeasurement measurement{};

            measurement.voltage_v = voltage_sensor.readVoltage();
            measurement.current_a = current_sensor.readCurrent();
            measurement.power_factor = POWER_FACTOR;

            // Calculate active power from the acquired electrical values.
            measurement.active_power_w = energicore::PowerCalculator::calculateActivePower(
                measurement.voltage_v, measurement.current_a, measurement.power_factor);

            // Validate the completed measurement snapshot.
            if (!measurement.isValid())
            {
                std::cerr << "[ERROR] Invalid electrical measurement.\n";
                return EXIT_FAILURE;
            }

            // Display the electrical measurement.
            std::cout << "[MEASUREMENT " << sample << "] "
                      << "Voltage: " << measurement.voltage_v << " V"
                      << " | Current: " << measurement.current_a << " A"
                      << " | PF: " << measurement.power_factor
                      << " | Active power: " << measurement.active_power_w << " W\n";
        }

        std::cout << "[INFO] Electrical simulation completed.\n";
    }
    catch (const std::exception& exception)
    {
        std::cerr << "[ERROR] " << exception.what() << '\n';
        return EXIT_FAILURE;
    }

    std::cout << "[INFO] Application shutting down.\n";

    return EXIT_SUCCESS;
}
