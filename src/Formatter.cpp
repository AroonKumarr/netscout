/**
 * @file Formatter.cpp
 * @brief Structured, colour-coded terminal output for scan results.
 *
 * Uses ANSI escape codes; degrades gracefully when stdout is not a TTY.
 */

#include "Formatter.h"

#include <iostream>
#include <iomanip>
#include <sstream>
#include <mutex>
#include <algorithm>
#include <unistd.h>   // isatty()

namespace netscout {

// ---------------------------------------------------------------------------
// ANSI colour helpers
// ---------------------------------------------------------------------------
namespace {

bool isTTY() { return ::isatty(STDOUT_FILENO) != 0; }

struct Colour {
    static const char* reset()  { return isTTY() ? "\033[0m"    : ""; }
    static const char* bold()   { return isTTY() ? "\033[1m"    : ""; }
    static const char* green()  { return isTTY() ? "\033[32m"   : ""; }
    static const char* red()    { return isTTY() ? "\033[31m"   : ""; }
    static const char* cyan()   { return isTTY() ? "\033[36m"   : ""; }
    static const char* yellow() { return isTTY() ? "\033[33m"   : ""; }
    static const char* grey()   { return isTTY() ? "\033[90m"   : ""; }
};

std::mutex printMu;   ///< Serialize concurrent terminal writes

} // anonymous namespace

// ---------------------------------------------------------------------------
// Formatter
// ---------------------------------------------------------------------------

void Formatter::printHeader(const ScanConfig& cfg) {
    std::cout
        << "\n"
        << Colour::bold() << Colour::cyan()
        << "  ╔══════════════════════════════════════════════╗\n"
        << "  ║           N E T S C O U T  v1.0.0           ║\n"
        << "  ╚══════════════════════════════════════════════╝"
        << Colour::reset() << "\n\n"
        << "  " << Colour::bold() << "Target  : " << Colour::reset()
                << Colour::yellow() << cfg.target << Colour::reset() << "\n"
        << "  " << Colour::bold() << "Range   : " << Colour::reset()
                << cfg.portStart << " – " << cfg.portEnd << "\n"
        << "  " << Colour::bold() << "Threads : " << Colour::reset()
                << cfg.threads << "\n"
        << "  " << Colour::bold() << "Timeout : " << Colour::reset()
                << cfg.timeoutMs << " ms\n"
        << "  " << Colour::bold() << "Banners : " << Colour::reset()
                << (cfg.grabBanner ? "enabled" : "disabled") << "\n"
        << "\n"
        << Colour::grey()
        << "  PORT     STATE    SERVICE          BANNER\n"
        << "  ──────   ──────   ──────────────   ──────────────────────────────\n"
        << Colour::reset();
}

void Formatter::printResult(const PortResult& r, bool openOnly) {
    if (openOnly && !r.open) return;

    std::lock_guard<std::mutex> lk(printMu);

    // Port column
    std::ostringstream line;
    line << "  " << std::setw(5) << r.port << "    ";

    // State column (coloured)
    if (r.open) {
        std::cout << line.str()
                  << Colour::green() << Colour::bold() << "OPEN  " << Colour::reset()
                  << "   ";
    } else {
        std::cout << line.str()
                  << Colour::grey() << "closed" << Colour::reset()
                  << "   ";
    }

    // Service column
    std::string svc = r.service.empty() ? "unknown" : r.service;
    std::cout << std::left << std::setw(16) << svc;

    // Banner (only non-empty on open ports with --banner)
    if (!r.banner.empty()) {
        std::string trimmed = r.banner.substr(0, 50);
        std::cout << Colour::cyan() << trimmed << Colour::reset();
    }

    std::cout << "\n";
}

void Formatter::printSummary(const std::vector<PortResult>& results,
                             double elapsedSec) {
    int openCount   = 0;
    int closedCount = 0;
    for (const auto& r : results) {
        if (r.open) ++openCount; else ++closedCount;
    }

    std::cout
        << "\n"
        << Colour::grey()
        << "  ──────────────────────────────────────────────\n"
        << Colour::reset()
        << "  " << Colour::bold() << "Scan complete\n" << Colour::reset()
        << "  Ports scanned : " << results.size()   << "\n"
        << "  " << Colour::green() << Colour::bold()
        << "Open          : " << openCount   << Colour::reset() << "\n"
        << "  " << Colour::grey()
        << "Closed/filtered: " << closedCount << Colour::reset() << "\n"
        << "  Elapsed       : " << std::fixed << std::setprecision(2)
                                << elapsedSec << " s\n\n";
}

} // namespace netscout
