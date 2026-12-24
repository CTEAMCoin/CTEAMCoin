Easy Build Guide
================

Quick overview of building CTEAM Core with Autotools and static dependencies.
CMake and vcpkg builds have been retired.

Quick Start
-----------

Build with static dependencies (recommended for production and releases):
```bash
./scripts/build-depends.sh --jobs 2
./src/qt/cteam-qt
```

Build against system dependencies:
```bash
./autogen.sh
./configure --without-libs
make -j$(nproc)
```

Prerequisites
-------------

See OS-specific guides:
- `doc/build-macos.md`
- `doc/build-linux.md`
- `doc/build-windows.md`

Common requirements:
- Git, C++17 compiler
- Autotools (`autoconf`, `automake`, `libtool`, `pkg-config`)
- Rust (`rust-toolchain` pinned to `1.91.1`, `cargo`)
- `libsodium`

Build Options
-------------

`./scripts/build-depends.sh` supports:

```bash
--no-gui       # Daemon only (faster)
--debug        # Debug build
--clean        # Clean rebuild
--jobs N       # Parallel jobs (default: auto)
--help         # Show all options
```

Build Outputs
-------------

Binaries are written under `src/`:
```
src/cteamd        - Daemon
src/cteam-cli     - CLI client
src/cteam-tx      - Transaction utility
src/qt/cteam-qt   - GUI wallet
```

Running
-------

```bash
# GUI wallet
./src/qt/cteam-qt

# Daemon
./src/cteamd -daemon
./src/cteam-cli getblockchaininfo
./src/cteam-cli stop

# Testnet
./src/cteamd -testnet -daemon
```

Data Directories
----------------

- macOS: `~/Library/Application Support/CTEAMPQ/`
- Linux: `~/.cteamcoin/`
- Windows: `%APPDATA%\CTEAMCoin\`

Backup `wallet.dat` - contains private keys.

Troubleshooting
---------------

**"cargo: command not found"**
```bash
curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh
source ~/.cargo/env
```

**Out of memory**
```bash
./scripts/build-depends.sh --jobs 2
```

**Clean rebuild**
```bash
./scripts/build-depends.sh --clean
```
