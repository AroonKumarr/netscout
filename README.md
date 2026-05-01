# NetScout 🔍

> A high-performance, multi-threaded TCP port scanner built in **C++17** with a companion **Rust** analytics module.

[![Build](https://img.shields.io/badge/build-passing-brightgreen)](#)
[![C++](https://img.shields.io/badge/C++-17-blue)](#)
[![Rust](https://img.shields.io/badge/Rust-2021-orange)](#)
[![License](https://img.shields.io/badge/license-MIT-lightgrey)](#)

---

## Project Overview

NetScout is an **original, production-quality** network reconnaissance tool that performs fast TCP connect scans against a given IP address or hostname over a configurable port range.

It was built from scratch as a systems-programming portfolio project targeting:
- Linux-based embedded/server products (Intra2net AG style)
- C++17 / STL / POSIX socket programming
- Multi-threaded performance engineering
- Rust FFI integration for critical utilities
- Clean modular architecture suitable for code review

---

## Features

| Feature | Details |
|---------|---------|
| **TCP Connect Scan** | Non-blocking `connect()` + `poll()` for accurate open/closed detection |
| **Multi-threaded** | Thread pool with atomic work queue; configurable 1–512 workers |
| **Banner Grabbing** | Captures HTTP HEAD response or raw greeting from open ports |
| **Service Lookup** | Built-in static DB of 80+ IANA port-to-service mappings |
| **Colour Output** | ANSI-coloured terminal output; degrades on non-TTY |
| **Structured Logging** | Thread-safe timestamped logger (file + optional stdout) |
| **Filtering** | `--open` flag suppresses closed/filtered port lines |
| **Rust Module** | Companion Rust crate: port chunking, category analysis, FFI-safe stats |
| **Automated Tests** | Self-contained test suite covering all core components |
| **Debug Build** | AddressSanitizer + UBSan build target |

---

## Tech Stack

| Layer | Technology |
|-------|-----------|
| Language | C++17 (core), Rust 2021 (analytics module) |
| Socket API | POSIX (`socket`, `connect`, `poll`, `fcntl`, `getaddrinfo`) |
| Threading | `std::thread` + `std::atomic` + `std::mutex` |
| Build | GNU Make (C++), Cargo (Rust) |
| Logging | Custom thread-safe logger (no external libs) |
| Testing | Custom harness (no framework dependency) |

---

## Architecture

```
netscout/
├── include/              # Public headers (modular separation)
│   ├── Scanner.h         # Port scanner interface + data types
│   ├── Logger.h          # Thread-safe logger
│   ├── ServiceDB.h       # Port → service name lookup
│   ├── CLI.h             # Argument parser
│   └── Formatter.h       # Structured terminal output
│
├── src/                  # Implementation files
│   ├── main.cpp          # Entry point: wires CLI → Scanner → Formatter
│   ├── Scanner.cpp       # Core: thread pool, probePort(), banner grab
│   ├── Logger.cpp        # Timestamped thread-safe logging
│   ├── ServiceDB.cpp     # 80+ port-to-service static map
│   ├── CLI.cpp           # Long/short flag parser, validation
│   └── Formatter.cpp     # ANSI-coloured output, summary table
│
├── tests/
│   └── test_scanner.cpp  # Automated tests (no external framework)
│
├── rust_module/          # Companion Rust crate
│   ├── Cargo.toml
│   └── src/
│       ├── lib.rs        # FFI exports + internal utilities
│       └── main.rs       # Standalone port_stats binary
│
├── logs/                 # Runtime log files (auto-created)
├── Makefile
└── README.md
```

### Scan Flow

```
main()
  │
  ├─ CLI::parse()         ← validate args → ScanConfig
  │
  ├─ Logger()             ← open log file
  │
  ├─ Formatter::printHeader()
  │
  └─ Scanner::run()
        │
        ├─ resolveTarget()          ← getaddrinfo / inet_pton
        │
        └─ Thread Pool [1..N]
              │
              ├─ nextPort.fetch_add()   ← atomic work queue
              │
              └─ probePort(port)
                    │
                    ├─ socket() + setNonBlocking()
                    ├─ connect() → poll() [timeoutMs]
                    ├─ getsockopt(SO_ERROR) → open/closed
                    └─ grabBanner() [if --banner]
```

---

## Building

### Prerequisites

```bash
# Ubuntu / Debian
sudo apt update
sudo apt install g++ make

# Optional: Rust module
curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh
source "$HOME/.cargo/env"
```

### Build

```bash
git clone https://github.com/AroonKumarr/netscout
cd netscout

make          # release build → ./netscout
make debug    # AddressSanitizer build
make test     # build + run tests

# Rust module
cd rust_module
cargo build --release
cargo test
```

---

## Usage

```bash
./netscout -t <target> [options]
```

### Options

| Flag | Long Form | Description | Default |
|------|-----------|-------------|---------|
| `-t` | `--target` | IP address or hostname | *(required)* |
| `-s` | `--start`  | First port | `1` |
| `-e` | `--end`    | Last port  | `1024` |
| `-j` | `--threads` | Worker threads | `64` |
| `-T` | `--timeout` | Connect timeout (ms) | `1000` |
| `-b` | `--banner` | Grab service banner | off |
| `-o` | `--open`   | Show only open ports | off |
| `-h` | `--help`   | Print help | — |
| `-v` | `--version` | Print version | — |

---

## Example Output

```
  ╔══════════════════════════════════════════════╗
  ║           N E T S C O U T  v1.0.0           ║
  ╚══════════════════════════════════════════════╝

  Target  : 192.168.1.1
  Range   : 1 – 1024
  Threads : 64
  Timeout : 1000 ms
  Banners : disabled

  PORT     STATE    SERVICE          BANNER
  ──────   ──────   ──────────────   ──────────────────────────────
     22    OPEN     ssh
     53    OPEN     dns
     80    OPEN     http
    443    OPEN     https

  ──────────────────────────────────────────────
  Scan complete
  Ports scanned : 1024
  Open          : 4
  Closed/filtered: 1020
  Elapsed       : 2.31 s
```

### Common Invocations

```bash
# Scan top 1024 ports
./netscout -t 192.168.1.1

# Full port scan with 256 threads
./netscout -t 10.0.0.1 -s 1 -e 65535 -j 256 --open

# Scan with banner grabbing
./netscout -t example.com -s 1 -e 1024 --banner --open

# Fast sweep of common ports only
./netscout -t 192.168.0.1 -s 20 -e 443 -j 32 -T 500 --open
```

### Rust Port Analyser

```bash
cd rust_module
echo "22 80 443 3306 5432" | cargo run --bin port_stats -- --threads 8
```

---

## Running Tests

```bash
make test
```

Test coverage:
- `ServiceDB` – 5 lookup assertions
- `CLI` – 8 parsing and validation tests
- `Scanner` – open port detection, closed port, result ordering
- `Logger` – write without crash
- `Formatter` – output smoke tests

---

## Future Improvements

1. **UDP scanning** – Extend `probePort()` to optionally send protocol-specific UDP probes (DNS, SNMP) and detect ICMP port-unreachable responses.

2. **OS fingerprinting** – Analyse TCP window size and option fields in the SYN-ACK to infer the remote OS family (Linux/Windows/BSD) without requiring raw sockets.

3. **JSON / XML output** – Add a `--format json` flag and corresponding `JsonFormatter` class so results can be piped into security pipelines or stored for later diffing.

---

## Interview Talking Points

### Project Explanation (60-second pitch)

> "NetScout is a multi-threaded TCP port scanner I built in C++17 to deepen my understanding of POSIX socket programming and concurrent systems design. The core idea is a thread-pool where each worker atomically claims the next port via `fetch_add`, opens a non-blocking socket, and uses `poll()` to enforce a millisecond-level timeout — the same pattern used in real network tools. I separated concerns into five modules: scanner, CLI parser, logger, service database, and formatter, so each component can be tested and evolved independently. I also added a companion Rust crate that exposes FFI-safe functions for port chunking and category analysis, which gave me practical experience with Rust's `no_mangle` and `extern C` interop."

### Technical Deep-Dives

- **Why non-blocking + poll() instead of blocking connect?**  
  Blocking `connect()` can hang for the full OS TCP timeout (~130 s). Non-blocking + `poll(timeoutMs)` gives us precise per-port control and lets all threads stay busy.

- **Why `std::atomic<uint32_t>` for the work queue?**  
  A mutex-protected queue works but adds contention. A single atomic counter that each thread `fetch_add(1)` is lock-free and scales linearly with thread count for this kind of independent task.

- **How does the Rust module interact with C++?**  
  The Rust crate is compiled as a `staticlib` exposing `extern "C"` functions. The C++ side calls them through a header with matching `extern "C"` declarations. No shared state — inputs/outputs are plain integers and C-string pointers.

---

## License

MIT — see [LICENSE](LICENSE)

---

*Built as an original portfolio project by Aroon Kumar | [github.com/AroonKumarr](https://github.com/AroonKumarr)*
