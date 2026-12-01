#include <chrono>
#include <cstdlib>
#include <exception>
#include <iomanip>
#include <iostream>
#include <thread>

#include "energicore/version.hpp"
#include "energicore/electrical_measurement.hpp"
#include "energicore/voltage_sensor.hpp"
#include "energicore/current_sensor.hpp"
#include "energicore/power_calculator.hpp"
#include "energicore/energy_calculator.hpp"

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

        constexpr auto ACQUISITION_INTERVAL = std::chrono::seconds{1};

        energicore::VoltageSensor voltage_sensor{230.0, 5.0};
        energicore::CurrentSensor current_sensor{5.0, 1.0};
        energicore::EnergyCalculator energy_calculator;

        std::cout << "[INFO] Application initialized successfully.\n";

        std::cout << "[INFO] Voltage sensor initialized.\n";
        std::cout << "[INFO] Nominal voltage: " << voltage_sensor.getNominalVoltage() << " V\n";

        std::cout << "[INFO] Voltage deviation: +/- " << voltage_sensor.getDeviation() << " V\n";

        std::cout << "[INFO] Current sensor initialized.\n";
        std::cout << "[INFO] Nominal current: " << current_sensor.getNominalCurrent() << " A\n";

        std::cout << "[INFO] Current deviation: +/- " << current_sensor.getDeviation() << " A\n";

        std::cout << "[INFO] Power calculator ready.\n";
        std::cout << "[INFO] Energy calculator ready.\n";
        std::cout << "[INFO] Power factor: " << POWER_FACTOR << '\n';

        std::cout << "[INFO] Acquisition interval: " << ACQUISITION_INTERVAL.count() << " s\n";

        using Clock = std::chrono::steady_clock;

        const auto start_time = Clock::now();

        auto previous_time = start_time;
        auto next_acquisition = start_time;

        double previous_power_w{0.0};

        std::cout << std::fixed;

        for (int sample = 1; sample <= SAMPLE_COUNT; ++sample)
        {
            // Wait until the scheduled acquisition time.
            std::this_thread::sleep_until(next_acquisition);

            const auto acquisition_time = Clock::now();

            energicore::ElectricalMeasurement measurement{};

            measurement.voltage_v = voltage_sensor.readVoltage();
            measurement.current_a = current_sensor.readCurrent();
            measurement.power_factor = POWER_FACTOR;

            // Calculate active power from the current measurement.
            measurement.active_power_w = energicore::PowerCalculator::calculateActivePower(
                measurement.voltage_v, measurement.current_a, measurement.power_factor);

            // Integrate the previous power over the elapsed interval.
            if (sample > 1)
            {
                const double elapsed_seconds =
                    std::chrono::duration<double>(acquisition_time - previous_time).count();

                measurement.energy_kwh =
                    energy_calculator.update(previous_power_w, elapsed_seconds);
            }
            else
            {
                measurement.energy_kwh = energy_calculator.getEnergy();
            }

            // Validate the completed measurement snapshot.
            if (!measurement.isValid())
            {
                std::cerr << "[ERROR] Invalid electrical measurement.\n";
                return EXIT_FAILURE;
            }

            const double total_elapsed_seconds =
                std::chrono::duration<double>(acquisition_time - start_time).count();

            // Display the acquired and calculated electrical values.
            std::cout << "[MEASUREMENT " << sample << "] " << std::setprecision(2)
                      << "Time: " << total_elapsed_seconds << " s"
                      << " | Voltage: " << measurement.voltage_v << " V"
                      << " | Current: " << measurement.current_a << " A"
                      << " | PF: " << measurement.power_factor
                      << " | Active power: " << measurement.active_power_w << " W"
                      << std::setprecision(6) << " | Energy: " << measurement.energy_kwh << " kWh"
                      << std::endl;

            // Store the current measurement for the next integration.
            previous_power_w = measurement.active_power_w;
            previous_time = acquisition_time;

            // Schedule the next acquisition.
            next_acquisition += ACQUISITION_INTERVAL;
        }

        std::cout << "[INFO] Electrical simulation completed.\n";

        std::cout << "[INFO] Total consumed energy: " << std::setprecision(6)
                  << energy_calculator.getEnergy() << " kWh\n";
    }
    catch (const std::exception& exception)
    {
        std::cerr << "[ERROR] " << exception.what() << '\n';
        return EXIT_FAILURE;
    }

    std::cout << "[INFO] Application shutting down.\n";

    return EXIT_SUCCESS;
}
