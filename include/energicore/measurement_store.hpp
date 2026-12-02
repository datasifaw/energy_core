#pragma once
#include "energicore/electrical_measurement.hpp"
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <mutex>
namespace energicore
{
struct MeasurementSnapshot
{
    ElectricalMeasurement measurement{};
    std::uint32_t sample_counter{0};
};
class MeasurementStore
{
public:
    void publish(const MeasurementSnapshot& value)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        snapshot_ = value;
        condition_.notify_all();
    }
    [[nodiscard]] MeasurementSnapshot read() const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return snapshot_;
    }
    [[nodiscard]] bool waitForFirstSample(std::chrono::milliseconds timeout)
    {
        std::unique_lock<std::mutex> lock(mutex_);
        return condition_.wait_for(lock, timeout, [this] { return snapshot_.sample_counter != 0; });
    }

private:
    mutable std::mutex mutex_;
    std::condition_variable condition_;
    MeasurementSnapshot snapshot_{};
};
} // namespace energicore
