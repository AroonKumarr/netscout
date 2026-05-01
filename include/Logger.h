#pragma once

#include <string>
#include <fstream>
#include <mutex>
#include <cstdint>

/**
 * @file Logger.h
 * @brief Thread-safe logger writing to both stdout and a log file.
 *
 * Log levels: DEBUG < INFO < WARN < ERROR
 * Only messages at or above the configured level are emitted.
 */

namespace netscout {

enum class LogLevel : uint8_t {
    DEBUG = 0,
    INFO  = 1,
    WARN  = 2,
    ERR   = 3   // "ERROR" is a macro on some platforms
};

class Logger {
public:
    /**
     * @param path     Path of the log file (created/appended).
     * @param level    Minimum level to emit.
     * @param toStdout Mirror log lines to stdout as well.
     */
    explicit Logger(const std::string& path,
                    LogLevel level    = LogLevel::INFO,
                    bool     toStdout = false);
    ~Logger();

    void debug(const std::string& msg);
    void info (const std::string& msg);
    void warn (const std::string& msg);
    void error(const std::string& msg);

private:
    void write(LogLevel lvl, const std::string& msg);

    std::ofstream file_;
    LogLevel      minLevel_;
    bool          toStdout_;
    std::mutex    mu_;

    static std::string levelTag(LogLevel lvl);
    static std::string timestamp();
};

} // namespace netscout
