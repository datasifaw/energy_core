#include "energicore/acquisition_service.hpp"
#include "energicore/voltage_sensor.hpp"
#include "energicore/current_sensor.hpp"
#include "energicore/power_calculator.hpp"
#include "energicore/energy_calculator.hpp"
#include <stdexcept>
#include <utility>
namespace energicore
{
AcquisitionService::AcquisitionService(MeasurementStore& store,
                                       std::chrono::milliseconds period,
                                       SampleObserver observer)
    : store_(store), period_(period), observer_(std::move(observer))
{
    if (period.count() <= 0)
        throw std::invalid_argument("Invalid acquisition period");
}
AcquisitionService::~AcquisitionService()
{
    stop();
}
void AcquisitionService::start()
{
    std::lock_guard<std::mutex> lock(lifecycle_mutex_);
    if (worker_.joinable())
        return;
    store_.publish({});
    failed_.store(false);
    running_.store(true);
    try
    {
        worker_ = std::thread(&AcquisitionService::run, this);
    }
    catch (...)
    {
        running_.store(false);
        throw;
    }
}
void AcquisitionService::stop()
{
    std::lock_guard<std::mutex> lifecycle(lifecycle_mutex_);
    {
        std::lock_guard<std::mutex> lock(wait_mutex_);
        running_.store(false);
        wakeup_.notify_all();
    }
    if (worker_.joinable())
        worker_.join();
}
bool AcquisitionService::isRunning() const noexcept
{
    return running_.load();
}
bool AcquisitionService::hasFailed() const noexcept
{
    return failed_.load();
}
void AcquisitionService::run() noexcept
{
    using Clock = std::chrono::steady_clock;
    try
    {
        VoltageSensor voltage;
        CurrentSensor current;
        EnergyCalculator energy;
        auto previous = Clock::now();
        auto next = previous;
        double previous_power = 0;
        std::uint32_t counter = 0;
        bool first = true;
        while (running_.load())
        {
            auto now = Clock::now();
            if (!first)
                static_cast<void>(energy.update(
                    previous_power, std::chrono::duration<double>(now - previous).count()));
            MeasurementSnapshot snapshot{};
            auto& m = snapshot.measurement;
            m.voltage_v = voltage.readVoltage();
            m.current_a = current.readCurrent();
            m.power_factor = 0.8;
            m.active_power_w =
                PowerCalculator::calculateActivePower(m.voltage_v, m.current_a, m.power_factor);
            m.energy_kwh = energy.getEnergy();
            m.timestamp = std::chrono::system_clock::now();
            snapshot.sample_counter = ++counter;
            // Persist before publishing so readers never see an uncommitted sample.
            if (observer_)
                observer_(snapshot);
            store_.publish(snapshot);
            previous_power = m.active_power_w;
            previous = now;
            first = false;
            next += period_;
            if (next <= Clock::now())
                next = Clock::now() + period_;
            std::unique_lock<std::mutex> lock(wait_mutex_);
            wakeup_.wait_until(lock, next, [this] { return !running_.load(); });
        }
    }
    catch (...)
    {
        failed_.store(true);
    }
    running_.store(false);
}
} // namespace energicore
