#include "energicore/acquisition_service.hpp"
#include <gtest/gtest.h>
#include <atomic>
#include <vector>
#include <stdexcept>
using namespace energicore;
using namespace std::chrono_literals;
TEST(Concurrency, InitialSnapshot)
{
    MeasurementStore s;
    EXPECT_EQ(s.read().sample_counter, 0u);
}
TEST(Concurrency, PublishAndRead)
{
    MeasurementStore s;
    MeasurementSnapshot v{};
    v.sample_counter = 42;
    v.measurement.voltage_v = 230;
    s.publish(v);
    EXPECT_EQ(s.read().sample_counter, 42u);
    EXPECT_DOUBLE_EQ(s.read().measurement.voltage_v, 230);
}
TEST(Concurrency, FirstSampleTimeout)
{
    MeasurementStore s;
    EXPECT_FALSE(s.waitForFirstSample(20ms));
}
TEST(Concurrency, FirstSampleNotification)
{
    MeasurementStore s;
    std::thread t(
        [&]
        {
            MeasurementSnapshot v{};
            v.sample_counter = 1;
            s.publish(v);
        });
    bool ready = s.waitForFirstSample(1s);
    t.join();
    EXPECT_TRUE(ready);
}
TEST(Concurrency, InvalidAcquisitionPeriod)
{
    MeasurementStore s;
    EXPECT_THROW(AcquisitionService(s, 0ms), std::invalid_argument);
}
TEST(Concurrency, AcquisitionStartAndStop)
{
    MeasurementStore s;
    AcquisitionService a(s, 10ms);
    a.start();
    EXPECT_TRUE(s.waitForFirstSample(2s));
    EXPECT_TRUE(a.isRunning());
    a.stop();
    EXPECT_FALSE(a.isRunning());
    EXPECT_FALSE(a.hasFailed());
}
TEST(Concurrency, RepeatedStartAndStop)
{
    MeasurementStore s;
    AcquisitionService a(s, 10ms);
    for (int i = 0; i < 10; ++i)
    {
        a.start();
        a.start();
        EXPECT_TRUE(s.waitForFirstSample(2s));
        a.stop();
        a.stop();
        EXPECT_FALSE(a.isRunning());
    }
}
TEST(Concurrency, AcquisitionContinuesWithoutReader)
{
    MeasurementStore s;
    AcquisitionService a(s, 10ms);
    a.start();
    ASSERT_TRUE(s.waitForFirstSample(2s));
    auto first = s.read();
    auto deadline = std::chrono::steady_clock::now() + 2s;
    while (s.read().sample_counter <= first.sample_counter &&
           std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(5ms);
    auto second = s.read();
    a.stop();
    EXPECT_GT(second.sample_counter, first.sample_counter);
    EXPECT_GE(second.measurement.energy_kwh, first.measurement.energy_kwh);
}
TEST(Concurrency, SnapshotConsistencyUnderLoad)
{
    MeasurementStore s;
    std::atomic<unsigned> errors{0};
    std::vector<std::thread> readers;
    for (int i = 0; i < 4; ++i)
        readers.emplace_back(
            [&]
            {
                for (int j = 0; j < 10000; ++j)
                {
                    auto v = s.read();
                    double n = v.sample_counter;
                    if (v.measurement.voltage_v != n || v.measurement.current_a != 2 * n ||
                        v.measurement.active_power_w != 3 * n)
                        ++errors;
                }
            });
    std::thread producer(
        [&]
        {
            for (std::uint32_t i = 1; i <= 10000; ++i)
            {
                MeasurementSnapshot v{};
                v.sample_counter = i;
                v.measurement.voltage_v = i;
                v.measurement.current_a = 2 * i;
                v.measurement.active_power_w = 3 * i;
                s.publish(v);
            }
        });
    producer.join();
    for (auto& t : readers)
        t.join();
    EXPECT_EQ(errors.load(), 0u);
    EXPECT_EQ(s.read().sample_counter, 10000u);
}
TEST(Concurrency, ResponsiveShutdown)
{
    MeasurementStore s;
    AcquisitionService a(s, 10s);
    a.start();
    ASSERT_TRUE(s.waitForFirstSample(2s));
    auto start = std::chrono::steady_clock::now();
    a.stop();
    EXPECT_LT(std::chrono::steady_clock::now() - start, 2s);
}
TEST(Concurrency, AutomaticThreadCleanup)
{
    MeasurementStore s;
    {
        AcquisitionService a(s, 10ms);
        a.start();
        ASSERT_TRUE(s.waitForFirstSample(2s));
    }
    auto n = s.read().sample_counter;
    std::this_thread::sleep_for(30ms);
    EXPECT_EQ(s.read().sample_counter, n);
}
