#pragma once

#include <string>
#include <vector>
#include <functional>
#include <cstdint>

/**
 * @file Scanner.h
 * @brief Core port scanner interface using TCP connect scanning.
 *
 * Provides multi-threaded TCP port scanning over a given IP and port range.
 * Each port attempt uses a non-blocking connect with configurable timeout.
 */

namespace netscout {

/// Result for a single port probe
struct PortResult {
    uint16_t    port;
    bool        open;
    std::string service;   ///< Known service name, or empty string
    std::string banner;    ///< HTTP/raw banner grabbed if available
};

/// Scan configuration passed by the CLI layer
struct ScanConfig {
    std::string  target;           ///< IP address or hostname
    uint16_t     portStart  = 1;
    uint16_t     portEnd    = 1024;
    int          threads    = 64;
    int          timeoutMs  = 1000; ///< Per-port connect timeout in milliseconds
    bool         grabBanner = false;
    bool         openOnly   = false;///< When true, suppress closed-port output
};

/// Callback invoked (from worker threads) each time a port result is ready
using ResultCallback = std::function<void(const PortResult&)>;

/**
 * @class Scanner
 * @brief Orchestrates the threaded TCP connect scan.
 *
 * Usage:
 *   Scanner s(config);
 *   auto results = s.run([](const PortResult& r){ // live print });
 */
class Scanner {
public:
    explicit Scanner(const ScanConfig& cfg);

    /**
     * @brief Execute the scan and return all results.
     * @param cb Optional callback called in real-time as each port resolves.
     * @return Vector of PortResult ordered by port number.
     */
    std::vector<PortResult> run(ResultCallback cb = nullptr);

private:
    ScanConfig cfg_;

    /// Worker: probe a single port, optionally grab a banner.
    PortResult probePort(uint16_t port) const;

    /// Resolve hostname -> IP string (cached after first call).
    std::string resolveTarget() const;
};

} // namespace netscout
