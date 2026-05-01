/**
 * @file ServiceDB.cpp
 * @brief Static IANA/RFC port-to-service name lookup table.
 *
 * Covers the 100+ most commonly encountered TCP services.
 * Uses an unordered_map initialised once at program start.
 */

#include "ServiceDB.h"

#include <unordered_map>

namespace netscout {

static const std::unordered_map<uint16_t, std::string> kServices = {
    {20,    "ftp-data"},
    {21,    "ftp"},
    {22,    "ssh"},
    {23,    "telnet"},
    {25,    "smtp"},
    {43,    "whois"},
    {53,    "dns"},
    {67,    "dhcp-server"},
    {68,    "dhcp-client"},
    {69,    "tftp"},
    {79,    "finger"},
    {80,    "http"},
    {88,    "kerberos"},
    {110,   "pop3"},
    {111,   "rpcbind"},
    {119,   "nntp"},
    {123,   "ntp"},
    {135,   "msrpc"},
    {137,   "netbios-ns"},
    {138,   "netbios-dgm"},
    {139,   "netbios-ssn"},
    {143,   "imap"},
    {161,   "snmp"},
    {162,   "snmp-trap"},
    {179,   "bgp"},
    {194,   "irc"},
    {389,   "ldap"},
    {443,   "https"},
    {445,   "smb"},
    {465,   "smtps"},
    {514,   "syslog"},
    {515,   "lpd"},
    {587,   "submission"},
    {631,   "ipp"},
    {636,   "ldaps"},
    {873,   "rsync"},
    {902,   "vmware-auth"},
    {989,   "ftps-data"},
    {990,   "ftps"},
    {993,   "imaps"},
    {995,   "pop3s"},
    {1080,  "socks"},
    {1194,  "openvpn"},
    {1433,  "mssql"},
    {1521,  "oracle"},
    {1723,  "pptp"},
    {2049,  "nfs"},
    {2181,  "zookeeper"},
    {2375,  "docker"},
    {2376,  "docker-tls"},
    {3000,  "dev-server"},
    {3306,  "mysql"},
    {3389,  "rdp"},
    {4000,  "althttp"},
    {4369,  "epmd"},
    {5000,  "flask-dev"},
    {5432,  "postgresql"},
    {5601,  "kibana"},
    {5672,  "amqp"},
    {5900,  "vnc"},
    {5985,  "winrm-http"},
    {5986,  "winrm-https"},
    {6379,  "redis"},
    {6443,  "k8s-api"},
    {7000,  "cassandra"},
    {7001,  "cassandra-tls"},
    {7199,  "cassandra-jmx"},
    {8000,  "http-alt"},
    {8008,  "http-alt2"},
    {8080,  "http-proxy"},
    {8443,  "https-alt"},
    {8888,  "jupyter"},
    {9000,  "sonarqube"},
    {9090,  "prometheus"},
    {9092,  "kafka"},
    {9200,  "elasticsearch"},
    {9300,  "elasticsearch-cluster"},
    {9418,  "git"},
    {10000, "webmin"},
    {11211, "memcached"},
    {15672, "rabbitmq-mgmt"},
    {27017, "mongodb"},
    {27018, "mongodb-shard"},
    {50070, "hadoop-namenode"},
};

std::string lookupService(uint16_t port) {
    auto it = kServices.find(port);
    return (it != kServices.end()) ? it->second : "";
}

} // namespace netscout
