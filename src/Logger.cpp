/**
 * @file Logger.cpp
 * @brief Thread-safe logger: file + optional stdout output.
 */

#include "Logger.h"

#include <iostream>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace netscout {

Logger::Logger(const std::string& path, LogLevel level, bool toStdout)
    : minLevel_(level), toStdout_(toStdout)
{
    file_.open(path, std::ios::app);
    if (!file_.is_open())
        throw std::runtime_error("Logger: cannot open log file: " + path);
}

Logger::~Logger() {
    if (file_.is_open()) file_.close();
}

void Logger::debug(const std::string& msg) { write(LogLevel::DEBUG, msg); }
void Logger::info (const std::string& msg) { write(LogLevel::INFO,  msg); }
void Logger::warn (const std::string& msg) { write(LogLevel::WARN,  msg); }
void Logger::error(const std::string& msg) { write(LogLevel::ERR,   msg); }

void Logger::write(LogLevel lvl, const std::string& msg) {
    if (lvl < minLevel_) return;

    std::string line = "[" + timestamp() + "] [" + levelTag(lvl) + "] " + msg + "\n";

    std::lock_guard<std::mutex> lk(mu_);
    file_ << line;
    file_.flush();
    if (toStdout_) std::clog << line;
}

std::string Logger::levelTag(LogLevel lvl) {
    switch (lvl) {
        case LogLevel::DEBUG: return "DEBUG";
        case LogLevel::INFO:  return "INFO ";
        case LogLevel::WARN:  return "WARN ";
        case LogLevel::ERR:   return "ERROR";
        default:              return "?????";
    }
}

std::string Logger::timestamp() {
    using namespace std::chrono;
    auto now   = system_clock::now();
    auto now_t = system_clock::to_time_t(now);
    auto ms    = duration_cast<milliseconds>(now.time_since_epoch()) % 1000;

    std::tm buf{};
    ::localtime_r(&now_t, &buf);

    std::ostringstream oss;
    oss << std::put_time(&buf, "%Y-%m-%d %H:%M:%S")
        << '.' << std::setfill('0') << std::setw(3) << ms.count();
    return oss.str();
}

} // namespace netscout
