#pragma once

#include "energicore/runtime_config.hpp"

#include <fstream>
#include <mutex>
#include <string>

namespace energicore
{
class Logger
{
public:
    explicit Logger(LogLevel minimum = LogLevel::Info, const std::filesystem::path& path = {});
    void log(LogLevel level, const std::string& message);

private:
    LogLevel minimum_;
    std::mutex mutex_;
    std::ofstream file_;
};
} // namespace energicore
