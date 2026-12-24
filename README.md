# CTEAM PQ

This is a fresh post-quantum chain for CTEAM. The previous chain, balances and wallets are independent. Use a new wallet and leave legacy backups intact. No public seeds are configured. Shielded payments are limited to regtest.

| Network | P2P | RPC | Genesis hash |
| --- | ---: | ---: | --- |
| main | 33110 | 33111 | `0000061cc3b5f18b602a79e033b8e896db79d30f7997acae6568c0f83c17b906` |
| test | 25176 | 25177 | `0000001e2043a69b96e61238b4321b0ce75cd55f01ea0fcee81523dbcf0c8e92` |
| regtest | 19346 | 19347 | `1c3a86b7577becef534f0a956e2f7392d5d876192bf618d3c6acfbbfdb254e9c` |

The payment URI scheme is `cteampq:`. Default data directories are `~/Library/Application Support/CTEAMPQ` on macOS, `~/.cteamcoin` on Linux and `%APPDATA%\CTEAMCoin` on Windows. The configuration filename is `cteamcoin.conf`.

The supply limit is 777,777,777 CTEAM. Block one allocates 303,333,333.03 CTEAM (39%) to its miner. The normal subsidy is 10 CTEAM, including a 6 CTEAM masternode share when payable. Collateral is 4,000 CTEAM. Mainnet targets 120 seconds per block and switches to proof of stake at height 10,081.

Build with the dependencies for your platform and `./autogen.sh && ./configure --with-gui=qt6 && make`. The binaries are `src/cteamd`, `src/cteam-cli`, `src/cteam-tx` and `src/qt/cteam-qt`. Use `-regtest` for local tests. See [COPYING](COPYING) for licensing and [src/chainparams.cpp](src/chainparams.cpp) for network definitions.
