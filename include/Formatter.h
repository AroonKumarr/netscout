#pragma once

#include "Scanner.h"
#include <vector>

/**
 * @file Formatter.h
 * @brief Structured output helpers for scan results.
 *
 * Provides:
 *  - printHeader()    – banner shown before scanning starts
 *  - printResult()    – single PortResult line (called in real-time)
 *  - printSummary()   – table + stats after all ports are done
 */

namespace netscout {

class Formatter {
public:
    static void printHeader(const ScanConfig& cfg);

    /// Prints a single result line. Thread-safe (internal mutex).
    static void printResult(const PortResult& r, bool openOnly);

    static void printSummary(const std::vector<PortResult>& results,
                             double elapsedSec);
};

} // namespace netscout
