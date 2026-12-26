#pragma once

#include <string>
#include <vector>
#include <chrono>
#include <cstddef>

namespace nitrogen {

// Logging and diagnostics
class Logger {
public:
    enum class Level { DEBUG, INFO, WARNING, ERROR, CRITICAL };

    static void SetLevel(Level level);
    static Level GetLevel();

    // Log a pre-formatted message string at the given level.
    static void Log(Level level, const std::string& message);

    // Rotate the log file if it exceeds max_size bytes.
    static bool RotateLogFile(const char* logpath, size_t max_size, int max_files);

private:
    static Level min_level_;
};

} // namespace nitrogen

// Convenience macros (used across the codebase).
#define LOG_DEBUG(...)   ::nitrogen::Logger::Log(::nitrogen::Logger::Level::DEBUG, __VA_ARGS__)
#define LOG_INFO(...)    ::nitrogen::Logger::Log(::nitrogen::Logger::Level::INFO, __VA_ARGS__)
#define LOG_WARNING(...) ::nitrogen::Logger::Log(::nitrogen::Logger::Level::WARNING, __VA_ARGS__)
#define LOG_ERROR(...)   ::nitrogen::Logger::Log(::nitrogen::Logger::Level::ERROR, __VA_ARGS__)
#define LOG_CRITICAL(...) ::nitrogen::Logger::Log(::nitrogen::Logger::Level::CRITICAL, __VA_ARGS__)
