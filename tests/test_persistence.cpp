#include "energicore/acquisition_service.hpp"
#include "energicore/logger.hpp"
#include "energicore/measurement_database.hpp"
#include "energicore/runtime_config.hpp"

#include <gtest/gtest.h>
#include <sqlite3.h>

#include <cstdlib>
#include <fstream>
#include <iterator>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using namespace energicore;
using namespace std::chrono_literals;
namespace
{
class TemporaryDirectory
{
public:
    TemporaryDirectory()
    {
        auto pattern = (std::filesystem::temp_directory_path() / "energicore-s4-XXXXXX").string();
        if (::mkdtemp(pattern.data()) == nullptr)
            throw std::runtime_error("Cannot create temporary directory");
        path = pattern;
    }
    ~TemporaryDirectory()
    {
        std::error_code error;
        std::filesystem::remove_all(path, error);
    }
    TemporaryDirectory(const TemporaryDirectory&) = delete;
    TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;
    std::filesystem::path path;
};

void writeFile(const std::filesystem::path& path, const std::string& content)
{
    std::ofstream output(path);
    output << content;
    if (!output)
        throw std::runtime_error("Cannot write test file");
}

std::string readFile(const std::filesystem::path& path)
{
    std::ifstream input(path);
    if (!input)
        throw std::runtime_error("Cannot read test file");
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

MeasurementSnapshot sample(std::uint32_t counter = 1)
{
    MeasurementSnapshot snapshot{};
    snapshot.sample_counter = counter;
    snapshot.measurement.voltage_v = 230.0;
    snapshot.measurement.current_a = 5.0;
    snapshot.measurement.active_power_w = 920.0;
    snapshot.measurement.energy_kwh = 0.001;
    snapshot.measurement.power_factor = 0.8;
    snapshot.measurement.timestamp = std::chrono::system_clock::time_point{123456ms};
    return snapshot;
}

// Read through a separate SQLite connection, as an external consumer would.
double queryNumber(const std::filesystem::path& path, const char* sql)
{
    sqlite3* raw = nullptr;
    const int open_result = sqlite3_open_v2(path.c_str(), &raw, SQLITE_OPEN_READONLY, nullptr);
    std::unique_ptr<sqlite3, decltype(&sqlite3_close_v2)> db(raw, sqlite3_close_v2);
    if (open_result != SQLITE_OK)
        throw std::runtime_error("Cannot open test database");
    sqlite3_stmt* statement = nullptr;
    const int prepare_result = sqlite3_prepare_v2(db.get(), sql, -1, &statement, nullptr);
    std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> query(statement, sqlite3_finalize);
    if (prepare_result != SQLITE_OK || sqlite3_step(query.get()) != SQLITE_ROW)
        throw std::runtime_error("Cannot query test database");
    return sqlite3_column_double(query.get(), 0);
}
} // namespace

TEST(RuntimeConfig, DefaultArguments)
{
    char executable[] = "energicore_modbus";
    char* argv[] = {executable};
    const auto config = parseRuntimeArguments(1, argv);
    EXPECT_EQ(config.port, 1502);
    EXPECT_EQ(config.sample_period, 1000ms);
    EXPECT_EQ(config.log_level, LogLevel::Info);
    EXPECT_TRUE(config.log_path.empty());
    EXPECT_TRUE(config.database_path.empty());
}

TEST(RuntimeConfig, LegacyPort)
{
    char executable[] = "energicore_modbus";
    char port[] = "2502";
    char* argv[] = {executable, port};
    EXPECT_EQ(parseRuntimeArguments(2, argv).port, 2502);
    char invalid[] = "2502x";
    argv[1] = invalid;
    EXPECT_THROW(static_cast<void>(parseRuntimeArguments(2, argv)), std::invalid_argument);
}

TEST(RuntimeConfig, LoadValidConfiguration)
{
    TemporaryDirectory directory;
    auto path = directory.path / "config.conf";
    writeFile(path,
              "# Comment\n\nport = 2502\nsample_period_ms = 25\nlog_level = debug\nlog_path = log "
              "dir/run.log\ndatabase_path = disabled\n");
    const auto config = loadRuntimeConfig(path);
    EXPECT_EQ(config.port, 2502);
    EXPECT_EQ(config.sample_period, 25ms);
    EXPECT_EQ(config.log_level, LogLevel::Debug);
    EXPECT_EQ(config.log_path, std::filesystem::path("log dir/run.log"));
    EXPECT_TRUE(config.database_path.empty());
}

TEST(RuntimeConfig, RejectInvalidEntries)
{
    TemporaryDirectory directory;
    auto path = directory.path / "config.conf";
    for (const auto* invalid : {"port=80",
                                "port=65536",
                                "port=1502x",
                                "sample_period_ms=0",
                                "sample_period_ms=60001",
                                "log_level=verbose",
                                "unknown=1",
                                "port=1502\nport=1503",
                                "not an assignment",
                                "log_path="})
    {
        SCOPED_TRACE(invalid);
        writeFile(path, invalid);
        EXPECT_THROW(static_cast<void>(loadRuntimeConfig(path)), std::invalid_argument);
    }
}

TEST(RuntimeConfig, RejectOutputPathCollision)
{
    TemporaryDirectory directory;
    auto path = directory.path / "config.conf";
    writeFile(path, "log_path=" + path.string());
    EXPECT_THROW(static_cast<void>(loadRuntimeConfig(path)), std::invalid_argument);
    auto db = (directory.path / "data.db").string();
    writeFile(path, "log_path=" + db + "\ndatabase_path=" + db);
    EXPECT_THROW(static_cast<void>(loadRuntimeConfig(path)), std::invalid_argument);
    writeFile(path, "log_path=" + db + "-wal\ndatabase_path=" + db);
    EXPECT_THROW(static_cast<void>(loadRuntimeConfig(path)), std::invalid_argument);
}

TEST(RuntimeConfig, MissingFile)
{
    TemporaryDirectory directory;
    EXPECT_THROW(static_cast<void>(loadRuntimeConfig(directory.path / "missing.conf")),
                 std::runtime_error);
}

TEST(Logger, LevelFilteringAndAppend)
{
    TemporaryDirectory directory;
    auto path = directory.path / "logs" / "test.log";
    {
        Logger logger(LogLevel::Info, path);
        logger.log(LogLevel::Debug, "hidden debug message");
        logger.log(LogLevel::Info, "first visible message");
    }
    {
        Logger logger(LogLevel::Error, path);
        logger.log(LogLevel::Warning, "hidden warning");
        logger.log(LogLevel::Error, "second visible message");
    }
    const auto text = readFile(path);
    EXPECT_NE(text.find("[INFO] first visible message"), std::string::npos);
    EXPECT_NE(text.find("[ERROR] second visible message"), std::string::npos);
    EXPECT_EQ(text.find("hidden"), std::string::npos);
}

TEST(Logger, ConcurrentWrites)
{
    TemporaryDirectory directory;
    auto path = directory.path / "concurrent.log";
    {
        Logger logger(LogLevel::Info, path);
        std::vector<std::thread> writers;
        for (int i = 0; i < 4; ++i)
            writers.emplace_back(
                [&, i]
                {
                    for (int j = 0; j < 5; ++j)
                        logger.log(LogLevel::Info,
                                   "writer " + std::to_string(i) + " line " + std::to_string(j));
                });
        for (auto& writer : writers)
            writer.join();
    }
    std::ifstream input(path);
    std::string line;
    int count = 0;
    while (std::getline(input, line))
    {
        EXPECT_NE(line.find("[INFO] writer "), std::string::npos);
        ++count;
    }
    EXPECT_EQ(count, 20);
}

TEST(Persistence, InsertAndReadBack)
{
    TemporaryDirectory directory;
    auto path = directory.path / "data" / "test.sqlite3";
    {
        MeasurementDatabase db(path);
        db.append(sample());
        EXPECT_GT(db.sessionId(), 0);
    }
    EXPECT_EQ(queryNumber(path, "SELECT count(*) FROM measurements"), 1.0);
    EXPECT_DOUBLE_EQ(queryNumber(path, "SELECT voltage_v FROM measurements"), 230.0);
    EXPECT_DOUBLE_EQ(queryNumber(path, "SELECT active_power_w FROM measurements"), 920.0);
    EXPECT_DOUBLE_EQ(queryNumber(path, "SELECT energy_kwh FROM measurements"), 0.001);
    EXPECT_EQ(queryNumber(path, "SELECT timestamp_ms FROM measurements"), 123456.0);
}

TEST(Persistence, RejectInvalidAndDuplicateSamples)
{
    MeasurementDatabase db(":memory:");
    EXPECT_THROW(db.append(sample(0)), std::invalid_argument);
    auto invalid = sample();
    invalid.measurement.voltage_v = std::numeric_limits<double>::quiet_NaN();
    EXPECT_THROW(db.append(invalid), std::invalid_argument);
    db.append(sample());
    EXPECT_THROW(db.append(sample()), std::runtime_error);
    EXPECT_NO_THROW(db.append(sample(2)));
}

TEST(Persistence, SessionsSurviveReopen)
{
    TemporaryDirectory directory;
    auto path = directory.path / "test.sqlite3";
    std::int64_t first = 0;
    {
        MeasurementDatabase db(path);
        first = db.sessionId();
        db.append(sample());
    }
    {
        MeasurementDatabase db(path);
        EXPECT_GT(db.sessionId(), first);
        db.append(sample());
    }
    EXPECT_EQ(queryNumber(path, "SELECT count(*) FROM sessions"), 2.0);
    EXPECT_EQ(queryNumber(path, "SELECT count(*) FROM measurements WHERE sample_counter=1"), 2.0);
}

TEST(Persistence, AcquisitionObserverPersistsBeforePublication)
{
    TemporaryDirectory directory;
    auto path = directory.path / "test.sqlite3";
    MeasurementDatabase db(path);
    MeasurementStore store;
    AcquisitionService service(
        store, 20ms, [&](const MeasurementSnapshot& value) { db.append(value); });
    service.start();
    ASSERT_TRUE(store.waitForFirstSample(5s));
    const auto first = store.read();
    const auto deadline = std::chrono::steady_clock::now() + 5s;
    while (store.read().sample_counter <= first.sample_counter &&
           std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(10ms);
    service.stop();
    const auto latest = store.read();
    EXPECT_FALSE(service.hasFailed());
    EXPECT_GT(latest.sample_counter, first.sample_counter);
    EXPECT_EQ(queryNumber(path, "SELECT count(*) FROM measurements"),
              static_cast<double>(latest.sample_counter));
}

TEST(Persistence, ObserverFailureStopsAcquisition)
{
    MeasurementStore store;
    AcquisitionService service(store,
                               20ms,
                               [](const MeasurementSnapshot&)
                               { throw std::runtime_error("Simulated persistence failure"); });
    service.start();
    const auto deadline = std::chrono::steady_clock::now() + 5s;
    while (service.isRunning() && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(10ms);
    service.stop();
    EXPECT_TRUE(service.hasFailed());
    EXPECT_FALSE(service.isRunning());
    EXPECT_EQ(store.read().sample_counter, 0u);
}
