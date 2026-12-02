#pragma once
#include "energicore/measurement_store.hpp"
#include <atomic>
#include <functional>
#include <thread>
namespace energicore
{
class AcquisitionService
{
public:
    using SampleObserver = std::function<void(const MeasurementSnapshot&)>;
    explicit AcquisitionService(MeasurementStore& store,
                                std::chrono::milliseconds period = std::chrono::milliseconds{1000},
                                SampleObserver observer = {});
    ~AcquisitionService();
    AcquisitionService(const AcquisitionService&) = delete;
    AcquisitionService& operator=(const AcquisitionService&) = delete;
    void start();
    void stop();
    [[nodiscard]] bool isRunning() const noexcept;
    [[nodiscard]] bool hasFailed() const noexcept;

private:
    void run() noexcept;
    MeasurementStore& store_;
    std::chrono::milliseconds period_;
    SampleObserver observer_;
    std::atomic<bool> running_{false}, failed_{false};
    std::mutex lifecycle_mutex_, wait_mutex_;
    std::condition_variable wakeup_;
    std::thread worker_;
};
} // namespace energicore
