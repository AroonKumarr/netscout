/**
 * @file Scanner.cpp
 * @brief Multi-threaded TCP connect port scanner implementation.
 *
 * Strategy
 * --------
 * 1. A shared atomic counter hands out port numbers to worker threads.
 * 2. Each worker calls probePort(), which opens a non-blocking socket and
 *    uses poll() to wait up to timeoutMs milliseconds for a connection.
 * 3. If connected AND banner-grabbing is enabled, we send a minimal HTTP
 *    GET or read raw bytes to capture the service greeting.
 * 4. Results are collected into a shared vector protected by a mutex, and
 *    the optional ResultCallback is called immediately so the caller can
 *    stream output to the terminal in real time.
 */

#include "Scanner.h"
#include "ServiceDB.h"

#include <sys/socket.h>
#include <sys/poll.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <netinet/in.h>

#include <thread>
#include <atomic>
#include <mutex>
#include <vector>
#include <stdexcept>
#include <cstring>
#include <algorithm>

namespace netscout {

// ---------------------------------------------------------------------------
// Internal helpers
// ---------------------------------------------------------------------------

namespace {

/// Set a file descriptor to non-blocking mode.
bool setNonBlocking(int fd) {
    int flags = ::fcntl(fd, F_GETFL, 0);
    if (flags < 0) return false;
    return ::fcntl(fd, F_SETFL, flags | O_NONBLOCK) == 0;
}

/// Attempt to grab a short banner from an already-connected socket.
std::string grabBanner(int fd, uint16_t port, int timeoutMs) {
    // For HTTP ports send a minimal request; for everything else just read.
    if (port == 80 || port == 8080 || port == 8000 || port == 443) {
        const char* req = "HEAD / HTTP/1.0\r\nHost: localhost\r\n\r\n";
        ::send(fd, req, std::strlen(req), MSG_NOSIGNAL);
    }

    struct pollfd pfd{fd, POLLIN, 0};
    int ready = ::poll(&pfd, 1, timeoutMs);
    if (ready <= 0) return "";

    char buf[256] = {};
    ssize_t n = ::recv(fd, buf, sizeof(buf) - 1, 0);
    if (n <= 0) return "";

    // Strip non-printable / control characters for clean display.
    std::string banner(buf, static_cast<size_t>(n));
    for (char& c : banner) {
        if (c == '\r' || c == '\n') { c = ' '; }
        else if (static_cast<unsigned char>(c) < 0x20 ||
                 static_cast<unsigned char>(c) > 0x7e) { c = '.'; }
    }
    // Trim trailing whitespace
    auto last = banner.find_last_not_of(' ');
    if (last != std::string::npos) banner = banner.substr(0, last + 1);

    return banner;
}

} // anonymous namespace

// ---------------------------------------------------------------------------
// Scanner public API
// ---------------------------------------------------------------------------

Scanner::Scanner(const ScanConfig& cfg) : cfg_(cfg) {}

std::vector<PortResult> Scanner::run(ResultCallback cb) {
    const std::string ip = resolveTarget();

    std::vector<PortResult> results;
    results.reserve(cfg_.portEnd - cfg_.portStart + 1u);
    std::mutex resultMu;

    // Atomic counter: each worker grabs the next available port.
    std::atomic<uint32_t> nextPort{cfg_.portStart};

    // ---- Worker lambda ----
    auto worker = [&]() {
        while (true) {
            uint32_t port = nextPort.fetch_add(1, std::memory_order_relaxed);
            if (port > cfg_.portEnd) break;

            PortResult r = probePort(static_cast<uint16_t>(port));
            r.service = lookupService(r.port);

            // Store result
            {
                std::lock_guard<std::mutex> lk(resultMu);
                results.push_back(r);
            }

            // Fire real-time callback (outside the lock for throughput)
            if (cb) cb(r);
        }
    };

    // ---- Spawn thread pool ----
    int numThreads = std::min<int>(
        cfg_.threads,
        static_cast<int>(cfg_.portEnd - cfg_.portStart + 1)
    );
    std::vector<std::thread> pool;
    pool.reserve(numThreads);
    for (int i = 0; i < numThreads; ++i)
        pool.emplace_back(worker);

    for (auto& t : pool) t.join();

    // Sort by port number for deterministic output.
    std::sort(results.begin(), results.end(),
              [](const PortResult& a, const PortResult& b){
                  return a.port < b.port;
              });

    return results;
}

// ---------------------------------------------------------------------------
// Scanner private methods
// ---------------------------------------------------------------------------

PortResult Scanner::probePort(uint16_t port) const {
    PortResult result{port, false, "", ""};

    const std::string ip = resolveTarget();

    int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return result;   // socket creation failed – treat as closed

    // Reuse addr so rapid scanning doesn't exhaust ephemeral ports as fast.
    int opt = 1;
    ::setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    setNonBlocking(fd);

    struct sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port   = htons(port);
    if (::inet_pton(AF_INET, ip.c_str(), &addr.sin_addr) != 1) {
        ::close(fd);
        return result;
    }

    int rc = ::connect(fd, reinterpret_cast<struct sockaddr*>(&addr),
                       sizeof(addr));

    if (rc == 0) {
        // Immediate connection (unusual but valid on loopback).
        result.open = true;
    } else if (errno == EINPROGRESS) {
        // Wait for the connection to complete or time out.
        struct pollfd pfd{fd, POLLOUT, 0};
        int ready = ::poll(&pfd, 1, cfg_.timeoutMs);
        if (ready > 0) {
            int soErr = 0;
            socklen_t len = sizeof(soErr);
            ::getsockopt(fd, SOL_SOCKET, SO_ERROR, &soErr, &len);
            result.open = (soErr == 0);
        }
    }
    // Any other errno (ECONNREFUSED, EHOSTUNREACH, …) → closed/filtered.

    if (result.open && cfg_.grabBanner) {
        result.banner = grabBanner(fd, port, cfg_.timeoutMs / 2);
    }

    ::close(fd);
    return result;
}

std::string Scanner::resolveTarget() const {
    // If it already looks like a dotted-quad, return as-is.
    struct in_addr probe{};
    if (::inet_pton(AF_INET, cfg_.target.c_str(), &probe) == 1)
        return cfg_.target;

    // Otherwise resolve via getaddrinfo.
    struct addrinfo hints{};
    hints.ai_family   = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    struct addrinfo* res = nullptr;
    if (::getaddrinfo(cfg_.target.c_str(), nullptr, &hints, &res) != 0 || !res)
        throw std::runtime_error("Cannot resolve host: " + cfg_.target);

    char ipBuf[INET_ADDRSTRLEN] = {};
    auto* sa = reinterpret_cast<struct sockaddr_in*>(res->ai_addr);
    ::inet_ntop(AF_INET, &sa->sin_addr, ipBuf, sizeof(ipBuf));
    ::freeaddrinfo(res);

    return std::string(ipBuf);
}

} // namespace netscout
