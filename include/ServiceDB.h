#pragma once

#include <string>
#include <cstdint>

/**
 * @file ServiceDB.h
 * @brief Static lookup table mapping well-known port numbers to service names.
 *
 * Covers the most common TCP services (IANA / RFC assignments).
 * Returns an empty string for unknown ports so callers can decide how to label them.
 */

namespace netscout {

/**
 * @brief Look up the canonical service name for a port.
 * @param port TCP port number.
 * @return Service name string (e.g. "http", "ssh") or "" if unknown.
 */
std::string lookupService(uint16_t port);

} // namespace netscout
