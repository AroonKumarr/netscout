# NetScout – Quick Start Guide

## Step-by-Step: Build & Run on Linux

### 1. Install prerequisites

```bash
sudo apt update && sudo apt install -y g++ make
# For Rust module (optional):
curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh
source "$HOME/.cargo/env"
```

### 2. Build the C++ binary

```bash
cd netscout
make
# Output: ./netscout
```

### 3. Run tests

```bash
make test
# Runs all unit + integration tests
```

### 4. Run the scanner

```bash
# Scan ports 1-1024 on localhost
./netscout -t 127.0.0.1

# Scan with open-only output and banner grabbing
./netscout -t 127.0.0.1 -s 1 -e 1024 --open --banner

# Full range with 256 threads
./netscout -t 192.168.1.1 -s 1 -e 65535 -j 256 --open

# Check logs
cat logs/netscout.log
```

### 5. Build & run the Rust module (optional)

```bash
cd rust_module
cargo build --release
cargo test

# Analyse a list of open ports
echo "22 80 443 3306 6379" | cargo run --bin port_stats -- --threads 8
```

### 6. Debug build (AddressSanitizer)

```bash
cd ..
make debug
./netscout -t 127.0.0.1 -s 1 -e 100
```

### 7. Clean up

```bash
make clean
```
