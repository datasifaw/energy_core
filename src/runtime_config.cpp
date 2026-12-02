#include "energicore/runtime_config.hpp"

#include <charconv>
#include <fstream>
#include <set>
#include <stdexcept>
#include <string>
#include <system_error>

namespace energicore
{
namespace
{
std::string trim(const std::string& value)
{
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
        return {};
    return value.substr(first, value.find_last_not_of(" \t\r\n") - first + 1);
}

int parseInteger(const std::string& value, int minimum, int maximum, const std::string& key)
{
    int result{};
    const auto end = value.data() + value.size();
    const auto parsed = std::from_chars(value.data(), end, result);
    if (parsed.ec != std::errc{} || parsed.ptr != end || result < minimum || result > maximum)
        throw std::invalid_argument("Invalid " + key + ": " + value);
    return result;
}

LogLevel parseLevel(const std::string& value)
{
    if (value == "debug")
        return LogLevel::Debug;
    if (value == "info")
        return LogLevel::Info;
    if (value == "warning")
        return LogLevel::Warning;
    if (value == "error")
        return LogLevel::Error;
    throw std::invalid_argument("Invalid log_level: " + value);
}

std::filesystem::path parsePath(const std::string& value)
{
    if (value == "disabled")
        return {};
    if (value.empty())
        throw std::invalid_argument("Empty path; use disabled explicitly");
    return value;
}

bool samePath(const std::filesystem::path& a, const std::filesystem::path& b)
{
    if (a.empty() || b.empty())
        return false;
    std::error_code error;
    if (std::filesystem::equivalent(a, b, error))
        return true;
    return std::filesystem::weakly_canonical(std::filesystem::absolute(a)) ==
           std::filesystem::weakly_canonical(std::filesystem::absolute(b));
}
} // namespace

RuntimeConfig loadRuntimeConfig(const std::filesystem::path& path)
{
    std::ifstream input(path);
    if (!input)
        throw std::runtime_error("Cannot open configuration: " + path.string());

    RuntimeConfig config;
    std::set<std::string> seen;
    std::string line;
    unsigned int line_number = 0;
    while (std::getline(input, line))
    {
        ++line_number;
        line = trim(line);
        if (line.empty() || line.front() == '#')
            continue;
        try
        {
            const auto separator = line.find('=');
            if (separator == std::string::npos)
                throw std::invalid_argument("Expected key=value");
            const auto key = trim(line.substr(0, separator));
            const auto value = trim(line.substr(separator + 1));
            if (!seen.insert(key).second)
                throw std::invalid_argument("Duplicate key: " + key);
            if (key == "port")
                config.port = parseInteger(value, 1024, 65535, key);
            else if (key == "sample_period_ms")
                config.sample_period =
                    std::chrono::milliseconds{parseInteger(value, 10, 60000, key)};
            else if (key == "log_level")
                config.log_level = parseLevel(value);
            else if (key == "log_path")
                config.log_path = parsePath(value);
            else if (key == "database_path")
                config.database_path = parsePath(value);
            else
                throw std::invalid_argument("Unknown key: " + key);
        }
        catch (const std::invalid_argument& error)
        {
            throw std::invalid_argument(path.string() + ":" + std::to_string(line_number) + ": " +
                                        error.what());
        }
    }
    if (input.bad())
        throw std::runtime_error("Error reading configuration: " + path.string());
    if (samePath(config.log_path, path) || samePath(config.database_path, path))
        throw std::invalid_argument("Output path must not overwrite the configuration file");
    if (samePath(config.log_path, config.database_path))
        throw std::invalid_argument("Log and database paths must be different");
    if (!config.database_path.empty())
    {
        for (const char* suffix : {"-wal", "-shm", "-journal"})
            if (samePath(config.log_path, config.database_path.string() + suffix))
                throw std::invalid_argument("Log path conflicts with SQLite sidecar file");
    }
    return config;
}

RuntimeConfig parseRuntimeArguments(int argc, char* argv[])
{
    if (argc == 1)
        return {};
    if (argc == 2)
    {
        RuntimeConfig config;
        config.port = parseInteger(argv[1], 1024, 65535, "port");
        return config;
    }
    if (argc == 3 && std::string(argv[1]) == "--config")
        return loadRuntimeConfig(argv[2]);
    throw std::invalid_argument("Usage: energicore_modbus [port] | --config <file>");
}
} // namespace energicore
