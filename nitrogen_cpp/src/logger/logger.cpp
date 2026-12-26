#include "logger/logger.hpp"

#include <cctype>
#include <cstdio>
#include <ctime>
#include <filesystem>

namespace nitrogen {

Logger::Level Logger::min_level_ = Level::INFO;

void Logger::SetLevel(Level level) {
    min_level_ = level;
}

Logger::Level Logger::GetLevel() {
    return min_level_;
}

void Logger::Log(Level level, const std::string& message) {
    if (level < min_level_) return;

    auto now = std::chrono::system_clock::now();
    auto time_t_now = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;

    char timestamp[32];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S",
              std::localtime(&time_t_now));

    const char* level_name = "INFO";
    switch (level) {
        case Level::DEBUG:    level_name = "DEBUG"; break;
        case Level::INFO:     level_name = "INFO";  break;
        case Level::WARNING:  level_name = "WARN";  break;
        case Level::ERROR:    level_name = "ERROR"; break;
        case Level::CRITICAL: level_name = "CRIT";  break;
    }

    std::printf("[%s %s] %s\n", timestamp, level_name, message.c_str());
}

bool Logger::RotateLogFile(const char* logpath, size_t max_size, int max_files) {
    namespace fs = std::filesystem;
    fs::path log_file(logpath);
    if (!fs::exists(log_file)) return false;

    // Simple rotation: shift .1 -> .2 -> ... -> .max_files, then rename current
    // to .1. Anything at max_files is overwritten.
    for (int i = max_files - 1; i >= 1; --i) {
        fs::path old_path = log_file;
        old_path += "." + std::to_string(i);
        if (fs::exists(old_path)) {
            fs::rename(old_path, log_file.string() + "." + std::to_string(i + 1));
        }
    }
    fs::rename(log_file, log_file.string() + ".1");

    return true;
}

} // namespace nitrogen
