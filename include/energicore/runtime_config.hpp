#pragma once

#include <chrono>
#include <filesystem>

namespace energicore
{

enum class LogLevel
{
    Debug,
    Info,
    Warning,
    Error
};

struct RuntimeConfig
{
    int port{1502};
    std::chrono::milliseconds sample_period{1000};
    LogLevel log_level{LogLevel::Info};
    std::filesystem::path log_path{};
    std::filesystem::path database_path{};
};

[[nodiscard]] RuntimeConfig loadRuntimeConfig(const std::filesystem::path& path);
[[nodiscard]] RuntimeConfig parseRuntimeArguments(int argc, char* argv[]);

} // namespace energicore
