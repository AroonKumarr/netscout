/**
 * @file CLI.cpp
 * @brief Command-line argument parsing for netscout.
 *
 * Supports both long (--flag value) and short (-f value) forms.
 * Validates all numeric ranges and prints descriptive errors.
 */

#include "CLI.h"

#include <iostream>
#include <stdexcept>
#include <string>
#include <cstring>
#include <climits>

namespace netscout {

static constexpr const char* VERSION = "1.0.0";

ScanConfig CLI::parse(int argc, char** argv) {
    ScanConfig cfg;
    bool targetSet = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg(argv[i]);

        auto nextVal = [&]() -> std::string {
            if (i + 1 >= argc)
                throw std::invalid_argument("Option '" + arg + "' requires a value.");
            return std::string(argv[++i]);
        };

        auto toPort = [&](const std::string& s) -> uint16_t {
            long v = std::stol(s);
            if (v < 1 || v > 65535)
                throw std::invalid_argument("Port out of range [1-65535]: " + s);
            return static_cast<uint16_t>(v);
        };

        if (arg == "--help" || arg == "-h") {
            printHelp(argv[0]);
            throw std::runtime_error("__help__");  // sentinel – not a real error
        }
        else if (arg == "--version" || arg == "-v") {
            printVersion();
            throw std::runtime_error("__version__");
        }
        else if (arg == "--target" || arg == "-t") {
            cfg.target = nextVal();
            targetSet  = true;
        }
        else if (arg == "--start" || arg == "-s") {
            cfg.portStart = toPort(nextVal());
        }
        else if (arg == "--end" || arg == "-e") {
            cfg.portEnd = toPort(nextVal());
        }
        else if (arg == "--threads" || arg == "-j") {
            int n = std::stoi(nextVal());
            if (n < 1 || n > 512)
                throw std::invalid_argument("Thread count must be 1–512.");
            cfg.threads = n;
        }
        else if (arg == "--timeout" || arg == "-T") {
            int ms = std::stoi(nextVal());
            if (ms < 50 || ms > 30000)
                throw std::invalid_argument("Timeout must be 50–30000 ms.");
            cfg.timeoutMs = ms;
        }
        else if (arg == "--banner" || arg == "-b") {
            cfg.grabBanner = true;
        }
        else if (arg == "--open" || arg == "-o") {
            cfg.openOnly = true;
        }
        else {
            throw std::invalid_argument("Unknown option: " + arg);
        }
    }

    if (!targetSet)
        throw std::invalid_argument("--target / -t is required.");

    if (cfg.portStart > cfg.portEnd)
        throw std::invalid_argument("--start must be <= --end.");

    return cfg;
}

void CLI::printHelp(const std::string& prog) {
    std::cout <<
R"(
  NetScout )" << VERSION << R"( – TCP Port Scanner
  ─────────────────────────────────────────────

  USAGE
    )" << prog << R"( -t <target> [OPTIONS]

  REQUIRED
    -t, --target  <ip/host>   Target IP address or hostname

  PORT RANGE
    -s, --start   <port>      First port to scan  (default: 1)
    -e, --end     <port>      Last  port to scan  (default: 1024)

  PERFORMANCE
    -j, --threads <n>         Worker thread count (default: 64, max: 512)
    -T, --timeout <ms>        Connect timeout ms  (default: 1000)

  OUTPUT
    -b, --banner              Grab service banner from open ports
    -o, --open                Show only open ports

  MISC
    -h, --help                Show this help
    -v, --version             Print version

  EXAMPLES
    )" << prog << R"( -t 192.168.1.1
    )" << prog << R"( -t 10.0.0.1 -s 1 -e 65535 -j 256 --open
    )" << prog << R"( -t example.com -s 1 -e 1024 --banner --open
)" << std::endl;
}

void CLI::printVersion() {
    std::cout << "netscout " << VERSION << "\n";
}

} // namespace netscout
