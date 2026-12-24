#!/usr/bin/env python3
# Copyright (c) 2026 The OrganicLife Coin developers
# Distributed under the MIT software license, see the accompanying file COPYING.
"""Fresh mainnet startup, wallet preparation and prelaunch refusal on isolated nodes."""

from pathlib import Path
import time

from test_framework.test_framework import PivxTestFramework
from test_framework.util import assert_equal, assert_raises_rpc_error


class PQMainnetTest(PivxTestFramework):
    def set_test_params(self):
        self.setup_clean_chain = True
        self.chain = "main"
        self.num_nodes = 1
        self.extra_args = [["-connect=0", "-dnsseed=0", "-discover=0", "-staking=1",
                            "-createwalletbackups=0"]]

    def run_test(self):
        node = self.nodes[0]
        genesis = "0000061cc3b5f18b602a79e033b8e896db79d30f7997acae6568c0f83c17b906"
        assert_equal(node.getblockchaininfo()["chain"], "main")
        assert_equal(node.getstakingstatus()["staking_state"], "proof_of_work")
        assert 0 <= node.getblockchaininfo()["verificationprogress"] <= 1
        assert_equal(node.getblockcount(), 0)
        assert_equal(node.getbestblockhash(), genesis)
        assert_equal(node.getnetworkinfo()["version"], 3000000)
        assert_raises_rpc_error(-32601, "Method not found", node.walletshieldedexperiment, "newreceiver")
        node.encryptwallet("isolated-mainnet-test")
        node.walletpassphrase("isolated-mainnet-test", 600)
        backup = Path(node.datadir) / "mainnet-address.dat"
        created = node.getnewpqaddress(str(backup))
        address = created["address"]
        assert address.startswith("cteampq1p")
        assert backup.is_file()
        assert created["payable"]
        assert_equal(node.getbalance(), 0)
        assert_equal(node.getpqfinalityinfo()["committee_size"], 0)
        assert_raises_rpc_error(-1, "regression testing", node.setmocktime, 1798070401)
        if time.time() < 1798070400:
            assert_raises_rpc_error(-8, "Mainnet launches on 2026-12-24 at 00:00:00 UTC",
                                    node.getblocktemplate)
        node.walletlock()
        self.restart_node(0, self.extra_args[0] + ["-mocktime=1798070401"])
        log = (Path(node.chain_path) / "debug.log").read_text(encoding="utf8")
        assert "block database contains a block which appears to be from the future" not in log
        assert "Reindexing block file" not in log
        assert_equal(node.getbestblockhash(), genesis)
        assert address in node.listpqaddresses()["addresses"]
        assert_equal(node.getwalletinfo()["unlocked_until"], 0)
        if time.time() < 1798070400:
            assert_raises_rpc_error(-8, "Mainnet launches on 2026-12-24 at 00:00:00 UTC",
                                    node.getblocktemplate)


if __name__ == "__main__":
    PQMainnetTest().main()
