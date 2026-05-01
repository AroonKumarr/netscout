//! # netscout_rust
//!
//! Performance-critical helper library for the NetScout C++ tool.
//!
//! Compiled as a `staticlib` so the C++ main binary can optionally
//! link against it for zero-copy port-range chunking and scan statistics.
//!
//! ## Exposed via FFI
//! - `ns_chunk_count` – how many chunks a range produces for N threads
//! - `ns_open_ratio`  – open-port percentage as f64
//! - `ns_classify_port` – returns a static ASCII label for a port

use std::os::raw::{c_uint, c_ushort, c_double, c_char};

/// Number of chunks (rounded up) for splitting [start, end] across `threads`.
///
/// # Safety
/// Pure arithmetic – always safe to call.
#[no_mangle]
pub extern "C" fn ns_chunk_count(
    start: c_ushort,
    end:   c_ushort,
    threads: c_uint,
) -> c_uint {
    if threads == 0 { return 0; }
    let total = (end as u32).saturating_sub(start as u32) + 1;
    total.div_ceil(threads)
}

/// Compute open-port ratio given total ports and open count.
///
/// Returns 0.0 if total_ports is 0 (avoid divide-by-zero).
#[no_mangle]
pub extern "C" fn ns_open_ratio(total_ports: c_uint, open_ports: c_uint) -> c_double {
    if total_ports == 0 { return 0.0; }
    open_ports as f64 / total_ports as f64
}

/// Classify a port into a static C-string category label.
///
/// Categories:
///   "web"       – HTTP/HTTPS family
///   "mail"      – SMTP/IMAP/POP3 family
///   "db"        – common database ports
///   "remote"    – SSH/Telnet/RDP/VNC
///   "infra"     – DNS, NTP, DHCP, SNMP, LDAP …
///   "devops"    – Docker, Kubernetes, CI tooling
///   "messaging" – AMQP, Kafka, Redis, RabbitMQ
///   "unknown"   – everything else
///
/// Returns a pointer to a static NUL-terminated ASCII string.
/// # Safety
/// The pointer is valid for the lifetime of the program.
#[no_mangle]
pub extern "C" fn ns_classify_port(port: c_ushort) -> *const c_char {
    let label: &[u8] = match port {
        80 | 443 | 8080 | 8000 | 8443 | 8008 => b"web\0",
        25 | 465 | 587 | 110 | 995 | 143 | 993 => b"mail\0",
        3306 | 5432 | 1433 | 1521 | 27017 | 6379 | 11211 | 9200 => b"db\0",
        22 | 23 | 3389 | 5900 | 5985 | 5986 => b"remote\0",
        53 | 123 | 67 | 68 | 161 | 162 | 389 | 636 | 111 => b"infra\0",
        2375 | 2376 | 6443 | 4369 | 50070 | 9000 | 9090 => b"devops\0",
        5672 | 9092 | 15672 | 4369 => b"messaging\0",
        _ => b"unknown\0",
    };
    label.as_ptr() as *const c_char
}

// ============================================================
// Internal (non-FFI) Rust utilities used by the standalone bin
// ============================================================

/// Partition a port range into roughly equal chunks for parallel workers.
pub fn chunk_range(start: u16, end: u16, n: u32) -> Vec<(u16, u16)> {
    if n == 0 || start > end { return vec![]; }
    let total = (end as u32 - start as u32) + 1;
    let chunk = total.div_ceil(n) as u16;

    let mut chunks = Vec::new();
    let mut cur = start;
    while cur <= end {
        let hi = cur.saturating_add(chunk - 1).min(end);
        chunks.push((cur, hi));
        if hi == end { break; }
        cur = hi + 1;
    }
    chunks
}

/// Simple histogram of port categories from a list of open ports.
pub fn category_histogram(open_ports: &[u16]) -> Vec<(String, usize)> {
    use std::collections::HashMap;
    let mut map: HashMap<&str, usize> = HashMap::new();
    for &p in open_ports {
        // reuse the same logic as FFI fn via a local helper
        let cat = classify(p);
        *map.entry(cat).or_insert(0) += 1;
    }
    let mut v: Vec<(String, usize)> = map.into_iter()
        .map(|(k, v)| (k.to_string(), v))
        .collect();
    v.sort_by(|a, b| b.1.cmp(&a.1));
    v
}

fn classify(port: u16) -> &'static str {
    match port {
        80 | 443 | 8080 | 8000 | 8443 | 8008 => "web",
        25 | 465 | 587 | 110 | 995 | 143 | 993 => "mail",
        3306 | 5432 | 1433 | 1521 | 27017 | 6379 | 11211 | 9200 => "db",
        22 | 23 | 3389 | 5900 | 5985 | 5986 => "remote",
        53 | 123 | 67 | 68 | 161 | 162 | 389 | 636 | 111 => "infra",
        2375 | 2376 | 6443 | 4369 | 50070 | 9000 | 9090 => "devops",
        5672 | 9092 | 15672 => "messaging",
        _ => "unknown",
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn chunk_count_basic() {
        // 10 ports, 3 threads → 4 chunks (ceil(10/3))
        assert_eq!(ns_chunk_count(1, 10, 3), 4);
    }

    #[test]
    fn open_ratio_half() {
        let r = ns_open_ratio(100, 50);
        assert!((r - 0.5).abs() < 1e-9);
    }

    #[test]
    fn open_ratio_zero_total() {
        assert_eq!(ns_open_ratio(0, 0), 0.0);
    }

    #[test]
    fn port_80_is_web() {
        let ptr = ns_classify_port(80);
        let s = unsafe { std::ffi::CStr::from_ptr(ptr) }.to_str().unwrap();
        assert_eq!(s, "web");
    }

    #[test]
    fn port_22_is_remote() {
        let ptr = ns_classify_port(22);
        let s = unsafe { std::ffi::CStr::from_ptr(ptr) }.to_str().unwrap();
        assert_eq!(s, "remote");
    }

    #[test]
    fn chunk_range_splits_evenly() {
        let chunks = chunk_range(1, 9, 3);
        assert_eq!(chunks.len(), 3);
        assert_eq!(chunks[0], (1, 3));
        assert_eq!(chunks[1], (4, 6));
        assert_eq!(chunks[2], (7, 9));
    }

    #[test]
    fn category_histogram_counts() {
        let open = vec![22u16, 80, 443, 3306, 5432];
        let hist = category_histogram(&open);
        // Should have web(2), remote(1), db(2) at minimum
        let find = |cat: &str| hist.iter().find(|(c,_)| c == cat).map(|(_,n)| *n).unwrap_or(0);
        assert_eq!(find("web"), 2);
        assert_eq!(find("remote"), 1);
        assert_eq!(find("db"), 2);
    }
}
