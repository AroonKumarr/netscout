#pragma once

#include "Scanner.h"
#include <string>

/**
 * @file CLI.h
 * @brief Command-line argument parser that produces a ScanConfig.
 *
 * Accepted flags:
 *   --target  / -t   <ip/host>
 *   --start   / -s   <port>
 *   --end     / -e   <port>
 *   --threads / -j   <n>
 *   --timeout / -T   <ms>
 *   --banner  / -b   (flag, enables banner grabbing)
 *   --open    / -o   (flag, show only open ports)
 *   --help    / -h
 *   --version / -v
 */

namespace netscout {

class CLI {
public:
    /**
     * @brief Parse argc/argv and return a validated ScanConfig.
     * @throws std::invalid_argument on bad input.
     * @throws std::runtime_error   if --help or --version was requested
     *         (message contains the help/version text).
     */
    static ScanConfig parse(int argc, char** argv);

private:
    static void printHelp(const std::string& prog);
    static void printVersion();
};

} // namespace netscout
