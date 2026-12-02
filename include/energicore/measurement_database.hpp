#pragma once

#include "energicore/measurement_store.hpp"

#include <cstdint>
#include <filesystem>

struct sqlite3;
struct sqlite3_stmt;

namespace energicore
{
// One writer owns this connection at a time; it is not a shared query API.
class MeasurementDatabase
{
public:
    explicit MeasurementDatabase(const std::filesystem::path& path);
    ~MeasurementDatabase();
    MeasurementDatabase(const MeasurementDatabase&) = delete;
    MeasurementDatabase& operator=(const MeasurementDatabase&) = delete;
    void append(const MeasurementSnapshot& snapshot);
    [[nodiscard]] std::int64_t sessionId() const noexcept
    {
        return session_id_;
    }

private:
    void close() noexcept;
    sqlite3* db_{nullptr};
    sqlite3_stmt* insert_{nullptr};
    std::int64_t session_id_{0};
};
} // namespace energicore
