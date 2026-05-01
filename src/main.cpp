/**
 * @file main.cpp
 * @brief NetScout – entry point.
 *
 * Ties together CLI parsing, logging, scanning, and formatted output.
 * Exit codes:
 *   0  – scan completed normally
 *   1  – bad arguments
 *   2  – runtime/network error
 */

#include "CLI.h"
#include "Scanner.h"
#include "Formatter.h"
#include "Logger.h"

#include <iostream>
#include <chrono>
#include <stdexcept>

int main(int argc, char** argv) {
    // ---- Parse CLI arguments ----
    netscout::ScanConfig cfg;
    try {
        cfg = netscout::CLI::parse(argc, argv);
    }
    catch (const std::runtime_error& e) {
        // __help__ / __version__ sentinels – not a real error
        return 0;
    }
    catch (const std::invalid_argument& e) {
        std::cerr << "\n  [!] " << e.what() << "\n"
                  << "      Run with --help for usage.\n\n";
        return 1;
    }

    // ---- Initialise logger ----
    netscout::Logger log("logs/netscout.log", netscout::LogLevel::INFO);
    log.info("Scan started: target=" + cfg.target +
             " ports=" + std::to_string(cfg.portStart) +
             "-" + std::to_string(cfg.portEnd));

    // ---- Print header ----
    netscout::Formatter::printHeader(cfg);

    // ---- Run scan ----
    netscout::Scanner scanner(cfg);

    auto t0 = std::chrono::steady_clock::now();

    std::vector<netscout::PortResult> results;
    try {
        results = scanner.run([&](const netscout::PortResult& r) {
            // Real-time callback: print each port as it resolves.
            netscout::Formatter::printResult(r, cfg.openOnly);
            if (r.open) {
                log.info("OPEN " + std::to_string(r.port) +
                         " (" + (r.service.empty() ? "unknown" : r.service) + ")" +
                         (r.banner.empty() ? "" : "  banner: " + r.banner));
            }
        });
    }
    catch (const std::exception& ex) {
        std::cerr << "\n  [!] Scan error: " << ex.what() << "\n";
        log.error(std::string("Scan error: ") + ex.what());
        return 2;
    }

    auto t1 = std::chrono::steady_clock::now();
    double elapsed = std::chrono::duration<double>(t1 - t0).count();

    // ---- Print summary ----
    netscout::Formatter::printSummary(results, elapsed);

    log.info("Scan finished in " + std::to_string(elapsed) + "s");
    return 0;
}
