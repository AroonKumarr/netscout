/**
 * @file test_scanner.cpp
 * @brief Automated tests for NetScout core components.
 *
 * Run with: make test
 */

#include "../include/ServiceDB.h"
#include "../include/CLI.h"
#include "../include/Scanner.h"
#include "../include/Formatter.h"
#include "../include/Logger.h"

#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

// ---------------------------------------------------------------------------
// Minimal test harness
// ---------------------------------------------------------------------------

static int gTests  = 0;
static int gPassed = 0;
static int gFailed = 0;

static void runTest(const std::string& name, void(*fn)()) {
    ++gTests;
    std::cout << "  [ ] " << name << " ... " << std::flush;
    try {
        fn();
        ++gPassed;
        std::cout << "\r  [\xE2\x9C\x93] " << name << "\n";
    } catch (const std::exception& ex) {
        ++gFailed;
        std::cout << "\r  [X] " << name << "  FAIL: " << ex.what() << "\n";
    } catch (...) {
        ++gFailed;
        std::cout << "\r  [X] " << name << "  FAIL: unknown exception\n";
    }
}

#define EXPECT_EQ(a,b) \
    do { if ((a) != (b)) throw std::runtime_error(std::string(#a " != " #b)); } while(0)
#define EXPECT_TRUE(x) \
    do { if (!(x)) throw std::runtime_error(#x " is false"); } while(0)
#define EXPECT_THROWS(expr) \
    do { bool _threw=false; try{(void)(expr);}catch(...){_threw=true;} \
         if(!_threw) throw std::runtime_error(#expr " did not throw"); } while(0)

// ---------------------------------------------------------------------------
// Helper: open a loopback TCP listener, return {fd, port}
// ---------------------------------------------------------------------------
static std::pair<int,uint16_t> makeListener() {
    int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) throw std::runtime_error("socket failed");
    int opt = 1;
    ::setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    struct sockaddr_in addr{};
    addr.sin_family      = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port        = 0;
    if (::bind(fd,(struct sockaddr*)&addr,sizeof(addr)) != 0)
        throw std::runtime_error("bind failed");
    ::listen(fd, 4);
    socklen_t len = sizeof(addr);
    ::getsockname(fd,(struct sockaddr*)&addr,&len);
    return {fd, ntohs(addr.sin_port)};
}

// ---------------------------------------------------------------------------
// ServiceDB tests
// ---------------------------------------------------------------------------
static void t_svc_http()    { EXPECT_EQ(netscout::lookupService(80),    "http"); }
static void t_svc_https()   { EXPECT_EQ(netscout::lookupService(443),   "https"); }
static void t_svc_ssh()     { EXPECT_EQ(netscout::lookupService(22),    "ssh"); }
static void t_svc_mysql()   { EXPECT_EQ(netscout::lookupService(3306),  "mysql"); }
static void t_svc_unknown() { EXPECT_EQ(netscout::lookupService(12345), ""); }

// ---------------------------------------------------------------------------
// CLI tests
// ---------------------------------------------------------------------------
static void t_cli_minimal() {
    const char* argv[] = {"ns", "-t", "127.0.0.1", nullptr};
    auto cfg = netscout::CLI::parse(3, const_cast<char**>(argv));
    EXPECT_EQ(cfg.target,    std::string("127.0.0.1"));
    EXPECT_EQ(cfg.portStart, 1);
    EXPECT_EQ(cfg.portEnd,   1024);
}
static void t_cli_range() {
    const char* argv[] = {"ns","-t","127.0.0.1","-s","20","-e","80",nullptr};
    auto cfg = netscout::CLI::parse(7, const_cast<char**>(argv));
    EXPECT_EQ(cfg.portStart, 20);
    EXPECT_EQ(cfg.portEnd,   80);
}
static void t_cli_threads() {
    const char* argv[] = {"ns","-t","127.0.0.1","--threads","16",nullptr};
    auto cfg = netscout::CLI::parse(5, const_cast<char**>(argv));
    EXPECT_EQ(cfg.threads, 16);
}
static void t_cli_banner() {
    const char* argv[] = {"ns","-t","127.0.0.1","--banner",nullptr};
    auto cfg = netscout::CLI::parse(4, const_cast<char**>(argv));
    EXPECT_TRUE(cfg.grabBanner);
}
static void t_cli_open() {
    const char* argv[] = {"ns","-t","127.0.0.1","--open",nullptr};
    auto cfg = netscout::CLI::parse(4, const_cast<char**>(argv));
    EXPECT_TRUE(cfg.openOnly);
}
static void t_cli_no_target() {
    const char* argv[] = {"ns","-s","1",nullptr};
    EXPECT_THROWS(netscout::CLI::parse(3, const_cast<char**>(argv)));
}
static void t_cli_bad_range() {
    const char* argv[] = {"ns","-t","127.0.0.1","-s","100","-e","50",nullptr};
    EXPECT_THROWS(netscout::CLI::parse(8, const_cast<char**>(argv)));
}
static void t_cli_unknown_flag() {
    const char* argv[] = {"ns","-t","127.0.0.1","--foobar",nullptr};
    EXPECT_THROWS(netscout::CLI::parse(4, const_cast<char**>(argv)));
}

// ---------------------------------------------------------------------------
// Scanner tests
// ---------------------------------------------------------------------------
static void t_scan_open() {
    auto [lfd, port] = makeListener();

    netscout::ScanConfig cfg;
    cfg.target    = "127.0.0.1";
    cfg.portStart = port;
    cfg.portEnd   = port;
    cfg.threads   = 1;
    cfg.timeoutMs = 500;

    netscout::Scanner scanner(cfg);
    auto results = scanner.run();
    ::close(lfd);

    EXPECT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].port, port);
    EXPECT_TRUE(results[0].open);
}

static void t_scan_count() {
    netscout::ScanConfig cfg;
    cfg.target    = "127.0.0.1";
    cfg.portStart = 1;
    cfg.portEnd   = 10;
    cfg.threads   = 4;
    cfg.timeoutMs = 200;

    netscout::Scanner scanner(cfg);
    auto results = scanner.run();
    EXPECT_EQ(results.size(), 10u);

    // Must be sorted
    for (size_t i = 1; i < results.size(); ++i)
        EXPECT_TRUE(results[i].port > results[i-1].port);
}

// ---------------------------------------------------------------------------
// Logger test
// ---------------------------------------------------------------------------
static void t_logger_writes() {
    netscout::Logger log("/tmp/netscout_test.log", netscout::LogLevel::DEBUG);
    log.debug("debug");
    log.info("info");
    log.warn("warn");
    log.error("error");
}

// ---------------------------------------------------------------------------
// Formatter smoke tests
// ---------------------------------------------------------------------------
static void t_fmt_header() {
    netscout::ScanConfig cfg;
    cfg.target    = "127.0.0.1";
    cfg.portStart = 1;
    cfg.portEnd   = 100;
    netscout::Formatter::printHeader(cfg);
}
static void t_fmt_result() {
    netscout::PortResult r{80, true, "http", ""};
    netscout::Formatter::printResult(r, false);
}
static void t_fmt_summary() {
    std::vector<netscout::PortResult> v{
        {22,  true,  "ssh",  ""},
        {80,  true,  "http", ""},
        {100, false, "",     ""}
    };
    netscout::Formatter::printSummary(v, 1.23);
}

// ---------------------------------------------------------------------------
// main
// ---------------------------------------------------------------------------
int main() {
    std::cout << "\n"
              << "  +=================================+\n"
              << "  |    NetScout Test Suite          |\n"
              << "  +=================================+\n\n";

    std::cout << "  [ServiceDB]\n";
    runTest("port 80 -> http",        t_svc_http);
    runTest("port 443 -> https",      t_svc_https);
    runTest("port 22 -> ssh",         t_svc_ssh);
    runTest("port 3306 -> mysql",     t_svc_mysql);
    runTest("port 12345 -> unknown",  t_svc_unknown);

    std::cout << "\n  [CLI]\n";
    runTest("minimal valid args",     t_cli_minimal);
    runTest("custom port range",      t_cli_range);
    runTest("--threads flag",         t_cli_threads);
    runTest("--banner flag",          t_cli_banner);
    runTest("--open flag",            t_cli_open);
    runTest("missing --target throws",t_cli_no_target);
    runTest("bad range throws",       t_cli_bad_range);
    runTest("unknown flag throws",    t_cli_unknown_flag);

    std::cout << "\n  [Scanner]\n";
    runTest("open loopback port detected", t_scan_open);
    runTest("range returns correct count", t_scan_count);

    std::cout << "\n  [Logger]\n";
    runTest("writes without throw",   t_logger_writes);

    std::cout << "\n  [Formatter]\n";
    runTest("printHeader no crash",   t_fmt_header);
    runTest("printResult no crash",   t_fmt_result);
    runTest("printSummary no crash",  t_fmt_summary);

    std::cout << "\n  ----------------------------------\n"
              << "  Results: " << gPassed << "/" << gTests << " passed";
    if (gFailed > 0)
        std::cout << "  (" << gFailed << " failed)";
    std::cout << "\n\n";

    return (gFailed > 0) ? 1 : 0;
}
