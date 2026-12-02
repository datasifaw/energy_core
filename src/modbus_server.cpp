#include <modbus.h>

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

#include <poll.h>
#include <unistd.h>

#include "energicore/current_sensor.hpp"
#include "energicore/electrical_measurement.hpp"
#include "energicore/energy_calculator.hpp"
#include "energicore/modbus_register_map.hpp"
#include "energicore/power_calculator.hpp"
#include "energicore/voltage_sensor.hpp"

namespace
{

volatile std::sig_atomic_t stop_requested = 0;

void handleSignal(int)
{
    stop_requested = 1;
}

// Owns a Linux file descriptor.
class FileDescriptor
{
public:
    explicit FileDescriptor(int descriptor = -1) : descriptor_{descriptor}
    {
    }

    ~FileDescriptor()
    {
        reset();
    }

    FileDescriptor(const FileDescriptor&) = delete;
    FileDescriptor& operator=(const FileDescriptor&) = delete;

    [[nodiscard]] int get() const noexcept
    {
        return descriptor_;
    }

    void reset(int descriptor = -1) noexcept
    {
        if (descriptor_ >= 0)
        {
            close(descriptor_);
        }

        descriptor_ = descriptor;
    }

private:
    int descriptor_;
};

int parsePort(int argc, char* argv[])
{
    constexpr int DEFAULT_PORT = 1502;

    if (argc == 1)
    {
        return DEFAULT_PORT;
    }

    if (argc != 2)
    {
        throw std::invalid_argument("Usage: energicore_modbus [port]");
    }

    std::size_t consumed = 0;

    const std::string argument{argv[1]};

    const int port = std::stoi(argument, &consumed);

    if (consumed != argument.size() || port < 1024 || port > 65535)
    {
        throw std::invalid_argument("Port must be between 1024 and 65535.");
    }

    return port;
}

} // namespace

int main(int argc, char* argv[])
{
    using namespace energicore;
    using Clock = std::chrono::steady_clock;

    std::signal(SIGINT, handleSignal);
    std::signal(SIGTERM, handleSignal);
    std::signal(SIGPIPE, SIG_IGN);

    try
    {
        const int port = parsePort(argc, argv);

        constexpr double POWER_FACTOR = 0.8;

        using ContextPtr = std::unique_ptr<modbus_t, decltype(&modbus_free)>;

        using MappingPtr = std::unique_ptr<modbus_mapping_t, decltype(&modbus_mapping_free)>;

        ContextPtr context{modbus_new_tcp("127.0.0.1", port), &modbus_free};

        if (!context)
        {
            throw std::runtime_error("Unable to allocate Modbus context.");
        }

        if (modbus_set_slave(context.get(), 1) == -1 ||
            modbus_set_indication_timeout(context.get(), 0, 500000) == -1 ||
            modbus_set_byte_timeout(context.get(), 0, 500000) == -1)
        {
            throw std::runtime_error(modbus_strerror(errno));
        }

        MappingPtr mapping{
            modbus_mapping_new(0, 0, 0, static_cast<int>(ModbusRegisterMap::REGISTER_COUNT)),
            &modbus_mapping_free};

        if (!mapping)
        {
            throw std::runtime_error("Unable to allocate Modbus register mapping.");
        }

        FileDescriptor server_socket{modbus_tcp_listen(context.get(), 4)};

        if (server_socket.get() == -1)
        {
            throw std::runtime_error(modbus_strerror(errno));
        }

        FileDescriptor client_socket;

        VoltageSensor voltage_sensor{230.0, 5.0};
        CurrentSensor current_sensor{5.0, 1.0};
        EnergyCalculator energy_calculator;

        ElectricalMeasurement measurement{};

        std::uint32_t sample_counter = 0U;

        auto previous_time = Clock::now();
        auto next_acquisition = previous_time;

        double previous_power_w = 0.0;

        std::cout << "[INFO] EnergiCore Modbus TCP Server\n"
                  << "[INFO] Listening on 127.0.0.1:" << port << std::endl;

        while (!stop_requested)
        {
            const auto now = Clock::now();

            if (now >= next_acquisition)
            {
                measurement.voltage_v = voltage_sensor.readVoltage();

                measurement.current_a = current_sensor.readCurrent();

                measurement.power_factor = POWER_FACTOR;

                measurement.active_power_w = PowerCalculator::calculateActivePower(
                    measurement.voltage_v, measurement.current_a, measurement.power_factor);

                if (sample_counter != 0U)
                {
                    const double elapsed_seconds =
                        std::chrono::duration<double>(now - previous_time).count();

                    measurement.energy_kwh =
                        energy_calculator.update(previous_power_w, elapsed_seconds);
                }

                measurement.timestamp = std::chrono::system_clock::now();

                ++sample_counter;

                const auto registers = ModbusRegisterMap::encode(measurement, sample_counter);

                std::copy(registers.begin(), registers.end(), mapping->tab_input_registers);

                previous_power_w = measurement.active_power_w;

                previous_time = now;

                next_acquisition = now + std::chrono::seconds{1};
            }

            // Serve one client at a time without worker threads.
            pollfd descriptor{};

            descriptor.fd = client_socket.get() >= 0 ? client_socket.get() : server_socket.get();

            descriptor.events = POLLIN;

            const int poll_result = poll(&descriptor, 1, 100);

            if (poll_result < 0)
            {
                if (errno == EINTR)
                {
                    continue;
                }

                throw std::runtime_error(modbus_strerror(errno));
            }

            if (poll_result == 0)
            {
                continue;
            }

            if (client_socket.get() < 0)
            {
                if (descriptor.revents & POLLIN)
                {
                    int listener = server_socket.get();

                    const int accepted = modbus_tcp_accept(context.get(), &listener);

                    if (accepted >= 0)
                    {
                        client_socket.reset(accepted);

                        std::cout << "[INFO] Client connected." << std::endl;
                    }
                    else if (errno != EINTR)
                    {
                        std::cerr << "[WARNING] Accept failed: " << modbus_strerror(errno)
                                  << std::endl;
                    }
                }
                else if (descriptor.revents & (POLLERR | POLLHUP | POLLNVAL))
                {
                    throw std::runtime_error("Listening socket failed.");
                }

                continue;
            }

            if (descriptor.revents & POLLIN)
            {
                std::uint8_t query[MODBUS_TCP_MAX_ADU_LENGTH]{};

                const int request_length = modbus_receive(context.get(), query);

                if (request_length > 0)
                {
                    if (modbus_reply(context.get(), query, request_length, mapping.get()) >= 0)
                    {
                        continue;
                    }
                }
                else if (request_length == 0)
                {
                    continue;
                }

                std::cout << "[INFO] Client disconnected." << std::endl;

                client_socket.reset();

                modbus_set_socket(context.get(), -1);
            }
            else if (descriptor.revents & (POLLERR | POLLHUP | POLLNVAL))
            {
                client_socket.reset();

                modbus_set_socket(context.get(), -1);
            }
        }

        std::cout << "[INFO] Modbus server stopped." << std::endl;

        return EXIT_SUCCESS;
    }
    catch (const std::exception& exception)
    {
        std::cerr << "[ERROR] " << exception.what() << '\n';

        return EXIT_FAILURE;
    }
}
