# Peer discovery

CTEAM starts without DNS seeds or fixed IP peers. Connect only to a node running this same chain and network. Check the [genesis hash and ports](../README.md) before connecting.

Use `-addnode=<host>:<port>` or add `addnode=<host>:<port>` to `cteamcoin.conf` in the corresponding data directory. Mainnet uses P2P port 33110 and testnet uses 25176. Keep RPC private.
