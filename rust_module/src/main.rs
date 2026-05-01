//! # port_stats – standalone Rust CLI
//!
//! Reads a newline-delimited list of open ports from stdin (or a file)
//! and prints a category breakdown + chunking plan for N threads.
//!
//! Usage:
//!   echo "22 80 443 3306" | cargo run --bin port_stats -- --threads 8
//!   cargo run --bin port_stats -- --file results.txt --threads 16

mod lib;

use lib::{chunk_range, category_histogram};
use std::env;
use std::io::{self, BufRead};

fn main() {
    let args: Vec<String> = env::args().collect();

    // Parse --threads N
    let threads: u32 = args.windows(2)
        .find(|w| w[0] == "--threads")
        .and_then(|w| w[1].parse().ok())
        .unwrap_or(64);

    // Read ports from stdin
    let stdin = io::stdin();
    let mut ports: Vec<u16> = Vec::new();
    for line in stdin.lock().lines().flatten() {
        for tok in line.split_whitespace() {
            if let Ok(p) = tok.parse::<u16>() {
                ports.push(p);
            }
        }
    }

    if ports.is_empty() {
        eprintln!("No ports provided. Pipe a list of open port numbers.");
        std::process::exit(1);
    }

    ports.sort_unstable();
    ports.dedup();

    let min_port = *ports.first().unwrap();
    let max_port = *ports.last().unwrap();

    println!("\n  ╔═══════════════════════════════╗");
    println!("  ║  NetScout Rust Port Analyser  ║");
    println!("  ╚═══════════════════════════════╝\n");

    println!("  Open ports  : {}", ports.len());
    println!("  Range       : {} – {}", min_port, max_port);
    println!("  Threads     : {}", threads);

    // Chunking plan
    let chunks = chunk_range(min_port, max_port, threads);
    println!("\n  Chunk plan ({} chunks for {} threads):", chunks.len(), threads);
    for (i, (s, e)) in chunks.iter().enumerate().take(10) {
        println!("    [{:>3}]  {} – {}", i+1, s, e);
    }
    if chunks.len() > 10 {
        println!("    … ({} more chunks)", chunks.len() - 10);
    }

    // Category histogram
    let hist = category_histogram(&ports);
    println!("\n  Category breakdown:");
    for (cat, count) in &hist {
        let bar: String = "█".repeat(*count);
        println!("    {:>12}  {:>3}  {}", cat, count, bar);
    }

    let ratio = ports.len() as f64 / (max_port - min_port + 1) as f64 * 100.0;
    println!("\n  Open ratio  : {:.1}% of scanned range\n", ratio);
}
