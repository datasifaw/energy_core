#include "energicore/logger.hpp"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace energicore
{
namespace
{
const char* levelName(LogLevel level)
{
    switch (level)
    {
        case LogLevel::Debug:
            return "DEBUG";
        case LogLevel::Info:
            return "INFO";
        case LogLevel::Warning:
            return "WARNING";
        case LogLevel::Error:
            return "ERROR";
    }
    return "UNKNOWN";
}

std::string timestamp()
{
    const auto now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm utc{};
    if (::gmtime_r(&now, &utc) == nullptr)
        throw std::runtime_error("Cannot format UTC timestamp");
    std::ostringstream stream;
    stream << std::put_time(&utc, "%Y-%m-%dT%H:%M:%SZ");
    return stream.str();
}
} // namespace

Logger::Logger(LogLevel minimum, const std::filesystem::path& path) : minimum_(minimum)
{
    if (!path.empty())
    {
        if (path.has_parent_path())
            std::filesystem::create_directories(path.parent_path());
        file_.open(path, std::ios::out | std::ios::app);
        if (!file_)
            throw std::runtime_error("Cannot open log file: " + path.string());
    }
}

void Logger::log(LogLevel level, const std::string& message)
{
    if (level < minimum_)
        return;
    std::lock_guard<std::mutex> lock(mutex_);
    const auto line = timestamp() + " [" + levelName(level) + "] " + message;
    auto& output = level == LogLevel::Error ? std::cerr : std::cout;
    output << line << std::endl;
    if (file_.is_open())
    {
        file_ << line << std::endl;
        if (!file_)
            throw std::runtime_error("Cannot write log file");
    }
}
} // namespace energicore
