#include <cstdlib>
#include <exception>
#include <iomanip>
#include <iostream>

#include "energicore/version.hpp"
#include "energicore/electrical_measurement.hpp"
#include "energicore/voltage_sensor.hpp"
#include "energicore/current_sensor.hpp"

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
        energicore::VoltageSensor voltage_sensor{230.0, 5.0};
        energicore::CurrentSensor current_sensor{5.0, 1.0};

        std::cout << "[INFO] Application initialized successfully.\n";

        std::cout << "[INFO] Voltage sensor initialized.\n";
        std::cout << "[INFO] Nominal voltage: " << voltage_sensor.getNominalVoltage() << " V\n";

        std::cout << "[INFO] Voltage deviation: +/- " << voltage_sensor.getDeviation() << " V\n";

        std::cout << "[INFO] Current sensor initialized.\n";
        std::cout << "[INFO] Nominal current: " << current_sensor.getNominalCurrent() << " A\n";

        std::cout << "[INFO] Current deviation: +/- " << current_sensor.getDeviation() << " A\n";

        std::cout << std::fixed << std::setprecision(2);

        for (int sample = 1; sample <= 10; ++sample)
        {
            energicore::ElectricalMeasurement measurement{};

            measurement.voltage_v = voltage_sensor.readVoltage();
            measurement.current_a = current_sensor.readCurrent();

            if (!measurement.isValid())
            {
                std::cerr << "[ERROR] Invalid electrical measurement.\n";
                return EXIT_FAILURE;
            }

            std::cout << "[MEASUREMENT " << sample << "] "
                      << "Voltage: " << measurement.voltage_v << " V"
                      << " | Current: " << measurement.current_a << " A\n";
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
