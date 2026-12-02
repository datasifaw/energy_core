#include "energicore/acquisition_service.hpp"
#include "energicore/modbus_register_map.hpp"
#include "energicore/runtime_config.hpp"
#include "energicore/logger.hpp"
#include "energicore/measurement_database.hpp"
#include <modbus.h>
#include <algorithm>
#include <cerrno>
#include <csignal>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <poll.h>
#include <pthread.h>
#include <unistd.h>
namespace
{
volatile std::sig_atomic_t stop_requested = 0;
void handleSignal(int)
{
    stop_requested = 1;
}
class FileDescriptor
{
public:
    explicit FileDescriptor(int fd = -1) : fd_(fd)
    {
    }
    ~FileDescriptor()
    {
        reset();
    }
    FileDescriptor(const FileDescriptor&) = delete;
    FileDescriptor& operator=(const FileDescriptor&) = delete;
    int get() const
    {
        return fd_;
    }
    void reset(int fd = -1)
    {
        if (fd_ >= 0)
            ::close(fd_);
        fd_ = fd;
    }

private:
    int fd_;
};
void check(int result, const char* operation)
{
    if (result < 0)
        throw std::runtime_error(std::string(operation) + ": " + modbus_strerror(errno));
}
} // namespace
int main(int argc, char** argv)
{
    using namespace energicore;
    using namespace std::chrono_literals;
    std::unique_ptr<Logger> logger;
    try
    {
        const auto config = parseRuntimeArguments(argc, argv);
        const int port = config.port;
        logger = std::make_unique<Logger>(config.log_level, config.log_path);
        std::signal(SIGINT, handleSignal);
        std::signal(SIGTERM, handleSignal);
        std::signal(SIGPIPE, SIG_IGN);
        std::unique_ptr<modbus_t, decltype(&modbus_free)> context(modbus_new_tcp("127.0.0.1", port),
                                                                  modbus_free);
        if (!context)
            throw std::runtime_error("Cannot create Modbus context");
        check(modbus_set_slave(context.get(), 1), "Device ID");
        check(modbus_set_indication_timeout(context.get(), 0, 500000), "Indication timeout");
        check(modbus_set_byte_timeout(context.get(), 0, 500000), "Byte timeout");
        std::unique_ptr<modbus_mapping_t, decltype(&modbus_mapping_free)> mapping(
            modbus_mapping_new(0, 0, 0, ModbusRegisterMap::REGISTER_COUNT), modbus_mapping_free);
        if (!mapping)
            throw std::runtime_error("Cannot create register mapping");
        FileDescriptor listener(modbus_tcp_listen(context.get(), 4));
        check(listener.get(), "TCP listen");
        FileDescriptor client;
        std::unique_ptr<MeasurementDatabase> database;
        if (!config.database_path.empty())
        {
            database = std::make_unique<MeasurementDatabase>(config.database_path);
            logger->log(LogLevel::Info,
                        "SQLite session opened: " + std::to_string(database->sessionId()));
        }
        MeasurementStore store;
        AcquisitionService acquisition(
            store,
            config.sample_period,
            [&](const MeasurementSnapshot& snapshot)
            {
                try
                {
                    if (database)
                        database->append(snapshot);
                    logger->log(LogLevel::Debug,
                                "Sample acquired: " + std::to_string(snapshot.sample_counter));
                }
                catch (const std::exception& error)
                {
                    try
                    {
                        logger->log(LogLevel::Error,
                                    std::string("Acquisition persistence failed: ") + error.what());
                    }
                    catch (...)
                    {
                        std::cerr << "[ERROR] " << error.what() << std::endl;
                    }
                    throw;
                }
            });
        sigset_t blocked, previous;
        sigemptyset(&blocked);
        sigaddset(&blocked, SIGINT);
        sigaddset(&blocked, SIGTERM);
        if (pthread_sigmask(SIG_BLOCK, &blocked, &previous) != 0)
            throw std::runtime_error("Cannot block signals");
        acquisition.start();
        if (pthread_sigmask(SIG_SETMASK, &previous, nullptr) != 0)
            throw std::runtime_error("Cannot restore signals");
        if (!store.waitForFirstSample(5s))
            throw std::runtime_error("Initial acquisition failed");
        logger->log(LogLevel::Info,
                    "Modbus TCP server listening on 127.0.0.1:" + std::to_string(port));
        logger->log(LogLevel::Info, "Acquisition worker started");
        while (!stop_requested)
        {
            if (acquisition.hasFailed())
                throw std::runtime_error("Acquisition worker failed");
            pollfd p{};
            p.fd = client.get() >= 0 ? client.get() : listener.get();
            p.events = POLLIN;
            int result = ::poll(&p, 1, 100);
            if (result < 0)
            {
                if (errno == EINTR)
                    continue;
                throw std::runtime_error("Poll failed");
            }
            if (result == 0)
                continue;
            if (client.get() < 0)
            {
                if (p.revents & POLLIN)
                {
                    int fd = listener.get();
                    int accepted = modbus_tcp_accept(context.get(), &fd);
                    if (accepted >= 0)
                    {
                        client.reset(accepted);
                        logger->log(LogLevel::Info, "Client connected");
                    }
                    else if (errno != EINTR)
                        check(accepted, "Accept");
                }
                else if (p.revents & (POLLERR | POLLHUP | POLLNVAL))
                    throw std::runtime_error("Listening socket failed");
                continue;
            }
            bool disconnected = false;
            if (p.revents & POLLIN)
            {
                std::uint8_t query[MODBUS_TCP_MAX_ADU_LENGTH]{};
                int length = modbus_receive(context.get(), query);
                if (length > 0)
                {
                    auto snapshot = store.read();
                    auto registers =
                        ModbusRegisterMap::encode(snapshot.measurement, snapshot.sample_counter);
                    std::copy(registers.begin(), registers.end(), mapping->tab_input_registers);
                    disconnected = modbus_reply(context.get(), query, length, mapping.get()) < 0;
                }
                else if (length < 0)
                    disconnected = true;
            }
            if (disconnected || (p.revents & (POLLERR | POLLHUP | POLLNVAL)))
            {
                client.reset();
                modbus_set_socket(context.get(), -1);
                logger->log(LogLevel::Info, "Client disconnected");
            }
        }
        acquisition.stop();
        if (acquisition.hasFailed())
            throw std::runtime_error("Acquisition worker failed");
        logger->log(LogLevel::Info, "Acquisition worker joined");
        logger->log(LogLevel::Info, "Modbus TCP server stopped");
        return 0;
    }
    catch (const std::exception& e)
    {
        try
        {
            if (logger)
                logger->log(LogLevel::Error, e.what());
            else
                std::cerr << "[ERROR] " << e.what() << std::endl;
        }
        catch (...)
        {
            std::cerr << "[ERROR] " << e.what() << std::endl;
        }
        return 1;
    }
}
