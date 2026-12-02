#include "energicore/measurement_database.hpp"

#include <sqlite3.h>

#include <chrono>
#include <memory>
#include <stdexcept>
#include <string>

namespace energicore
{
namespace
{
void check(sqlite3* db, int result, int expected, const char* operation)
{
    if (result != expected)
        throw std::runtime_error(std::string(operation) + ": " +
                                 (db ? sqlite3_errmsg(db) : sqlite3_errstr(result)));
}

void execute(sqlite3* db, const char* sql)
{
    check(db, sqlite3_exec(db, sql, nullptr, nullptr, nullptr), SQLITE_OK, "SQLite SQL execution");
}

using Statement = std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)>;
Statement prepare(sqlite3* db, const char* sql)
{
    sqlite3_stmt* raw = nullptr;
    const int result = sqlite3_prepare_v2(db, sql, -1, &raw, nullptr);
    Statement statement(raw, sqlite3_finalize);
    check(db, result, SQLITE_OK, "SQLite prepare");
    return statement;
}

std::int64_t epochMilliseconds(std::chrono::system_clock::time_point time)
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(time.time_since_epoch()).count();
}
} // namespace

MeasurementDatabase::MeasurementDatabase(const std::filesystem::path& path)
{
    if (path.empty())
        throw std::invalid_argument("Database path is empty");
    if (path.has_parent_path())
        std::filesystem::create_directories(path.parent_path());
    try
    {
        const int result =
            sqlite3_open_v2(path.c_str(),
                            &db_,
                            SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX,
                            nullptr);
        check(db_, result, SQLITE_OK, "SQLite open");
        check(db_, sqlite3_busy_timeout(db_, 1000), SQLITE_OK, "SQLite busy timeout");
        execute(db_, "PRAGMA foreign_keys=ON; PRAGMA journal_mode=WAL; PRAGMA synchronous=FULL;");
        execute(db_, R"sql(
            CREATE TABLE IF NOT EXISTS sessions (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                started_at_ms INTEGER NOT NULL
            );
            CREATE TABLE IF NOT EXISTS measurements (
                session_id INTEGER NOT NULL REFERENCES sessions(id),
                sample_counter INTEGER NOT NULL CHECK(sample_counter > 0),
                timestamp_ms INTEGER NOT NULL,
                voltage_v REAL NOT NULL,
                current_a REAL NOT NULL,
                active_power_w REAL NOT NULL,
                energy_kwh REAL NOT NULL,
                power_factor REAL NOT NULL,
                PRIMARY KEY (session_id, sample_counter)
            );
        )sql");
        auto session = prepare(db_, "INSERT INTO sessions(started_at_ms) VALUES(?1)");
        check(db_,
              sqlite3_bind_int64(
                  session.get(), 1, epochMilliseconds(std::chrono::system_clock::now())),
              SQLITE_OK,
              "Bind session timestamp");
        check(db_, sqlite3_step(session.get()), SQLITE_DONE, "Insert session");
        session_id_ = sqlite3_last_insert_rowid(db_);
        auto insert = prepare(db_, R"sql(
            INSERT INTO measurements(session_id, sample_counter, timestamp_ms, voltage_v, current_a, active_power_w, energy_kwh, power_factor)
            VALUES(?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8)
        )sql");
        insert_ = insert.release();
    }
    catch (...)
    {
        close();
        throw;
    }
}

MeasurementDatabase::~MeasurementDatabase()
{
    close();
}

void MeasurementDatabase::close() noexcept
{
    if (insert_)
        sqlite3_finalize(insert_);
    insert_ = nullptr;
    if (db_)
        sqlite3_close_v2(db_);
    db_ = nullptr;
}

void MeasurementDatabase::append(const MeasurementSnapshot& snapshot)
{
    const auto& m = snapshot.measurement;
    if (snapshot.sample_counter == 0 || !m.isValid())
        throw std::invalid_argument("Invalid measurement snapshot");
    // Reset even after an earlier failed step; that error was reported by the caller.
    sqlite3_reset(insert_);
    check(db_, sqlite3_clear_bindings(insert_), SQLITE_OK, "Clear measurement bindings");
    check(db_, sqlite3_bind_int64(insert_, 1, session_id_), SQLITE_OK, "Bind session ID");
    check(db_,
          sqlite3_bind_int64(insert_, 2, snapshot.sample_counter),
          SQLITE_OK,
          "Bind sample counter");
    check(db_,
          sqlite3_bind_int64(insert_, 3, epochMilliseconds(m.timestamp)),
          SQLITE_OK,
          "Bind timestamp");
    check(db_, sqlite3_bind_double(insert_, 4, m.voltage_v), SQLITE_OK, "Bind voltage");
    check(db_, sqlite3_bind_double(insert_, 5, m.current_a), SQLITE_OK, "Bind current");
    check(db_, sqlite3_bind_double(insert_, 6, m.active_power_w), SQLITE_OK, "Bind power");
    check(db_, sqlite3_bind_double(insert_, 7, m.energy_kwh), SQLITE_OK, "Bind energy");
    check(db_, sqlite3_bind_double(insert_, 8, m.power_factor), SQLITE_OK, "Bind power factor");
    check(db_, sqlite3_step(insert_), SQLITE_DONE, "Insert measurement");
    check(db_, sqlite3_reset(insert_), SQLITE_OK, "Reset measurement insert");
}
} // namespace energicore
