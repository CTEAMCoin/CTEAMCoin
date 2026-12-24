// Copyright (c) 2010 Satoshi Nakamoto
// Copyright (c) 2009-2015 The Bitcoin developers
// Copyright (c) 2014-2015 The Dash developers
// Copyright (c) 2015-2022 The PIVX Core developers
// Copyright (c) 2026 The OrganicLife Coin developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include "chainparams.h"

#include "chainparamsseeds.h"
#include "consensus/merkle.h"
#include "tinyformat.h"
#include "utilstrencodings.h"

#include <assert.h>

static CBlock CreateGenesisBlock(const char* pszTimestamp, const CScript& genesisOutputScript, uint32_t nTime, uint32_t nNonce, uint32_t nBits, int32_t nVersion, const CAmount& genesisReward)
{
    CMutableTransaction txNew;
    txNew.nVersion = 1;
    txNew.vin.resize(1);
    txNew.vout.resize(1);
    txNew.vin[0].scriptSig = CScript() << 486604799 << CScriptNum(4) << std::vector<unsigned char>((const unsigned char*)pszTimestamp, (const unsigned char*)pszTimestamp + strlen(pszTimestamp));
    txNew.vout[0].nValue = genesisReward;
    txNew.vout[0].scriptPubKey = genesisOutputScript;

    CBlock genesis;
    genesis.vtx.push_back(std::make_shared<const CTransaction>(std::move(txNew)));
    genesis.hashPrevBlock.SetNull();
    genesis.nVersion = nVersion;
    genesis.nTime    = nTime;
    genesis.nBits    = nBits;
    genesis.nNonce   = nNonce;
    genesis.hashMerkleRoot = BlockMerkleRoot(genesis);
    return genesis;
}

void CChainParams::UpdateNetworkUpgradeParameters(Consensus::UpgradeIndex idx, int nActivationHeight)
{
    assert(idx > Consensus::BASE_NETWORK && idx < Consensus::MAX_NETWORK_UPGRADES);
    consensus.vUpgrades[idx].nActivationHeight = nActivationHeight;
}

namespace {
static constexpr int64_t GOVERNANCE_CYCLE_SECONDS = 14 * 24 * 60 * 60;
// Two 14-day governance cycles share the monthly treasury budget.
static constexpr CAmount MONTHLY_GOVERNANCE_BUDGET = 55555 * COIN;
static constexpr CAmount GOVERNANCE_CYCLE_BUDGET = MONTHLY_GOVERNANCE_BUDGET / 2;
static constexpr int GOVERNANCE_MAX_CYCLE_PAYMENTS = 26; // ~1 year at 14-day cycles
static constexpr CAmount ORGANICLIFE_PUBLIC_PREMINE = 30333333303000000;

static int BudgetCycleBlocksFromTargetSpacing(int64_t targetSpacing)
{
    if (targetSpacing <= 0) {
        targetSpacing = 1;
    }
    return static_cast<int>(GOVERNANCE_CYCLE_SECONDS / targetSpacing);
}
} // namespace

/**
 * Build the genesis block.
 *
 * Note: the genesis coinbase output is not spendable in this codebase.
 */
static CBlock CreateOrganicLifeGenesisBlock(const char* pszTimestamp, uint32_t nTime, uint32_t nNonce, uint32_t nBits, int32_t nVersion, const CAmount& genesisReward)
{
    const CScript genesisOutputScript = CScript() << ParseHex("04c10e83b2703ccf322f7dbd62dd5855ac7c10bd055814ce121ba32607d573b8810c02c0582aed05b4deb9c4b77b26d92428c61256cd42774babea0a073b2ed0c9") << OP_CHECKSIG;
    return CreateGenesisBlock(pszTimestamp, genesisOutputScript, nTime, nNonce, nBits, nVersion, genesisReward);
}

static CBlock CreateGenesisBlock(uint32_t nTime, uint32_t nNonce, uint32_t nBits, int32_t nVersion, const CAmount& genesisReward)
{
    return CreateOrganicLifeGenesisBlock("CTEAM PQ Genesis regtest 1798070400", nTime, nNonce, nBits, nVersion, genesisReward);
}

// this one is for testing only
static Consensus::LLMQParams llmq_test = {
        .type = Consensus::LLMQ_TEST,
        .name = "llmq_test",
        .size = 3,
        .minSize = 2,
        .threshold = 2,

        .dkgInterval = 20, // one every 20 minutes
        .dkgPhaseBlocks = 2,
        .dkgMiningWindowStart = 10, // dkgPhaseBlocks * 5 = after finalization
        .dkgMiningWindowEnd = 15,
        .dkgBadVotesThreshold = 2,

        .signingActiveQuorumCount = 2, // just a few ones to allow easier testing

        .keepOldConnections = 3,
        .recoveryMembers = 3,

        .cacheDkgInterval = 60,
};

static Consensus::LLMQParams llmq50_60 = {
        .type = Consensus::LLMQ_50_60,
        .name = "llmq_50_60",
        .size = 50,
        .minSize = 40,
        .threshold = 30,

        .dkgInterval = 60, // one DKG per hour
        .dkgPhaseBlocks = 6,
        .dkgMiningWindowStart = 30, // dkgPhaseBlocks * 5 = after finalization
        .dkgMiningWindowEnd = 40,
        .dkgBadVotesThreshold = 40,

        .signingActiveQuorumCount = 24, // a full day worth of LLMQs

        .keepOldConnections = 25,
        .recoveryMembers = 25,

        .cacheDkgInterval = 600,
};

static Consensus::LLMQParams llmq400_60 = {
        .type = Consensus::LLMQ_400_60,
        .name = "llmq_400_60",
        .size = 400,
        .minSize = 300,
        .threshold = 240,

        .dkgInterval = 60 * 12, // one DKG every 12 hours
        .dkgPhaseBlocks = 10,
        .dkgMiningWindowStart = 50, // dkgPhaseBlocks * 5 = after finalization
        .dkgMiningWindowEnd = 70,
        .dkgBadVotesThreshold = 300,

        .signingActiveQuorumCount = 4, // two days worth of LLMQs

        .keepOldConnections = 5,
        .recoveryMembers = 100,

        .cacheDkgInterval = 60 * 12 * 10, // dkgInterval * 10
};

// Used for deployment and min-proto-version signaling, so it needs a higher threshold
static Consensus::LLMQParams llmq400_85 = {
        .type = Consensus::LLMQ_400_85,
        .name = "llmq_400_85",
        .size = 400,
        .minSize = 350,
        .threshold = 340,

        .dkgInterval = 60 * 24, // one DKG every 24 hours
        .dkgPhaseBlocks = 10,
        .dkgMiningWindowStart = 50, // dkgPhaseBlocks * 5 = after finalization
        .dkgMiningWindowEnd = 70, // give it a larger mining window to make sure it is mined
        .dkgBadVotesThreshold = 300,

        .signingActiveQuorumCount = 4, // four days worth of LLMQs

        .keepOldConnections = 5,
        .recoveryMembers = 100,

        .cacheDkgInterval = 60 * 24 * 10, // dkgInterval * 10
};

/**
 * Main network
 */
/**
 * What makes a good checkpoint block?
 * + Is surrounded by blocks with reasonable timestamps
 *   (no blocks before with a timestamp after, none after with
 *    timestamp before)
 * + Contains no strange transactions
 */
static MapCheckpoints mapCheckpoints = {
    {0, uint256S("0x0000061cc3b5f18b602a79e033b8e896db79d30f7997acae6568c0f83c17b906")},
};

static const CCheckpointData data = {
    &mapCheckpoints,
    1798070400, // * UNIX timestamp of genesis checkpoint block (0)
    0,          // * total number of transactions between genesis and last checkpoint
    1800        // * estimated number of transactions per day after checkpoint
};

static MapCheckpoints mapCheckpointsTestnet = {
    {0, uint256S("0x0000001e2043a69b96e61238b4321b0ce75cd55f01ea0fcee81523dbcf0c8e92")},
};

static const CCheckpointData dataTestnet = {
    &mapCheckpointsTestnet,
    1798070400,  // timestamp of genesis checkpoint block (0)
    0,           // estimated tx count
    500};        // estimated tx per day

static MapCheckpoints mapCheckpointsRegtest = {{0, uint256S("0x1c3a86b7577becef534f0a956e2f7392d5d876192bf618d3c6acfbbfdb254e9c")}};
static const CCheckpointData dataRegtest = {
    &mapCheckpointsRegtest,
    1798070400,
    1,
    100};

class CMainParams : public CChainParams
{
public:
    CMainParams()
    {
        strNetworkID = "main";

        consensus.nLaunchTime = 1798070400; // 2026-12-24 00:00:00 UTC
        genesis = CreateOrganicLifeGenesisBlock("CTEAM PQ Genesis main 1798070400", consensus.nLaunchTime, 2319356, 0x1e0ffff0, 1, 0 * COIN);
        consensus.hashGenesisBlock = genesis.GetHash();
        assert(consensus.hashGenesisBlock == uint256S("0x0000061cc3b5f18b602a79e033b8e896db79d30f7997acae6568c0f83c17b906"));
        assert(genesis.hashMerkleRoot == uint256S("0x3f6b1174cc8938476807f317336149c9b9d244533dd15a2ad46106cc1a348181"));

        consensus.fPowAllowMinDifficultyBlocks = false;
        consensus.fPowNoRetargeting = false;
        consensus.powLimit   = uint256S("0x00000fffffffffffffffffffffffffffffffffffffffffffffffffffffffffff");
        consensus.posLimitV1 = uint256S("0x000000ffffffffffffffffffffffffffffffffffffffffffffffffffffffffff");
        consensus.posLimitV2 = uint256S("0x00000fffffffffffffffffffffffffffffffffffffffffffffffffffffffffff");
        consensus.nBudgetFeeConfirmations = 6;      // Number of confirmations for the finalization fee
        consensus.nCoinbaseMaturity = 100;
        consensus.nFutureTimeDriftPoW = 7200;  // 2 hours - generous clock skew tolerance
        consensus.nFutureTimeDriftPoS = 900;   // 15 minutes (7.5 blocks for 2-min blocks) - for network latency
        consensus.nMaxMoneyOut = 777777777 * COIN;
        consensus.nPremineReward = ORGANICLIFE_PUBLIC_PREMINE;
        consensus.nBlockSubsidy = 10 * COIN;
        consensus.nMNCollateralAmt = 4000 * COIN;
        // Masternode rewards are only paid after PoS starts (see GetMasternodePayment()).
        consensus.nMNBlockReward = 0 * COIN;
        consensus.nNewMNBlockReward = 6 * COIN;
        consensus.nMNCollateralMinConf = 15;
        consensus.nPQServiceWindow = 240;
        consensus.nProposalEstablishmentTime = 60 * 60 * 24;    // must be at least a day old to make it into a budget
        consensus.nStakeMinAge = 60 * 60;
        consensus.nStakeMinDepth = 600;
        consensus.nTargetTimespan = 80 * 60;
        consensus.nTargetTimespanV2 = 60 * 60;
        consensus.nTargetSpacing = 120;
        consensus.nBudgetCycleBlocks = BudgetCycleBlocksFromTargetSpacing(consensus.nTargetSpacing); // 14 days
        consensus.nBudgetCycleAmount = GOVERNANCE_CYCLE_BUDGET;
        consensus.nTimeSlotLength = 15;
        consensus.nMaxProposalPayments = GOVERNANCE_MAX_CYCLE_PAYMENTS;

        // spork keys
        consensus.strSporkPubKey.clear();
        consensus.strSporkPubKeyOld = "";
        consensus.nTime_EnforceNewSporkKey = 0;
        consensus.nTime_RejectOldSporkKey = 0;

        // height-based activations (no legacy chain history on OrganicLife)
        consensus.height_last_invalid_UTXO = -1;

        consensus.nPivxBadBlockTime = 0;
        consensus.nPivxBadBlockBits = 0;

        // Network upgrades
        consensus.vUpgrades[Consensus::BASE_NETWORK].nActivationHeight =
                Consensus::NetworkUpgrade::ALWAYS_ACTIVE;
        consensus.vUpgrades[Consensus::UPGRADE_TESTDUMMY].nActivationHeight =
                Consensus::NetworkUpgrade::NO_ACTIVATION_HEIGHT;
        consensus.vUpgrades[Consensus::UPGRADE_POS].nActivationHeight           = 10081;
        consensus.vUpgrades[Consensus::UPGRADE_POS_V2].nActivationHeight        = 10081;
        consensus.vUpgrades[Consensus::UPGRADE_BIP65].nActivationHeight         = Consensus::NetworkUpgrade::ALWAYS_ACTIVE;
        consensus.vUpgrades[Consensus::UPGRADE_V3_4].nActivationHeight          = 10081;
        consensus.vUpgrades[Consensus::UPGRADE_V4_0].nActivationHeight          = 10081;
        consensus.vUpgrades[Consensus::UPGRADE_V5_0].nActivationHeight          = 10081;
        consensus.vUpgrades[Consensus::UPGRADE_V5_2].nActivationHeight          = 10081;
        consensus.vUpgrades[Consensus::UPGRADE_V5_3].nActivationHeight          = 10081;
        consensus.vUpgrades[Consensus::UPGRADE_V5_5].nActivationHeight          = 10081;
        consensus.vUpgrades[Consensus::UPGRADE_V5_6].nActivationHeight          = 10081;
        consensus.vUpgrades[Consensus::UPGRADE_V6_0].nActivationHeight          = Consensus::NetworkUpgrade::ALWAYS_ACTIVE;
        consensus.vUpgrades[Consensus::UPGRADE_V6_1_GOV].nActivationHeight      = Consensus::NetworkUpgrade::ALWAYS_ACTIVE;
        consensus.vUpgrades[Consensus::UPGRADE_PQ].nActivationHeight           = 1;
        consensus.vUpgrades[Consensus::UPGRADE_PQ_MASTERNODES].nActivationHeight = 1;
        consensus.vUpgrades[Consensus::UPGRADE_PQ_SERVICE].nActivationHeight = 1;

        /**
         * The message start string is designed to be unlikely to occur in normal data.
         * The characters are rarely used upper ASCII, not valid as UTF-8, and produce
         * a large 4-byte int at any alignment.
         */
        pchMessageStart[0] = 0x49;
        pchMessageStart[1] = 0x80;
        pchMessageStart[2] = 0xb3;
        pchMessageStart[3] = 0xdf;
        nDefaultPort = 33110;


        base58Prefixes[PUBKEY_ADDRESS] = {0xF0, 0x49, 0x80, 0xB3, 0xDF};
        base58Prefixes[SCRIPT_ADDRESS] = {0xF1, 0x49, 0x80, 0xB3, 0xDF};
        base58Prefixes[STAKING_ADDRESS] = {0xF2, 0x49, 0x80, 0xB3, 0xDF};
        base58Prefixes[EXCHANGE_ADDRESS] = {0xF3, 0x49, 0x80, 0xB3, 0xDF};
        base58Prefixes[SECRET_KEY] = {0xF4, 0x49, 0x80, 0xB3, 0xDF};
        base58Prefixes[EXT_PUBLIC_KEY] = {0xF5, 0x49, 0x80, 0xB3, 0xDF};
        base58Prefixes[EXT_SECRET_KEY] = {0xF6, 0x49, 0x80, 0xB3, 0xDF};
        // BIP44 coin type is from https://github.com/satoshilabs/slips/blob/master/slip-0044.md
        base58Prefixes[EXT_COIN_TYPE] = {0xC9, 0x80, 0xB3, 0xDF};

        // Bootstrap peers above use the mainnet default port.

        // Reject non-standard transactions by default
        fRequireStandard = true;

        // Sapling
        bech32HRPs[SAPLING_PAYMENT_ADDRESS]      = "cteam";
        bech32HRPs[SAPLING_FULL_VIEWING_KEY]     = "cteamviews";
        bech32HRPs[SAPLING_INCOMING_VIEWING_KEY] = "cteamivks";
        bech32HRPs[SAPLING_EXTENDED_SPEND_KEY]   = "cteam-secret-spending-key-main";
        bech32HRPs[SAPLING_EXTENDED_FVK]         = "cteamxviews";

        bech32HRPs[BLS_SECRET_KEY]               = "cteam-bls-sk";
        bech32HRPs[BLS_PUBLIC_KEY]               = "cteam-bls-pk";

        // long living quorum params
        consensus.llmqs[Consensus::LLMQ_50_60] = llmq50_60;
        consensus.llmqs[Consensus::LLMQ_400_60] = llmq400_60;
        consensus.llmqs[Consensus::LLMQ_400_85] = llmq400_85;
        consensus.llmqs[Consensus::LLMQ_TEST] = llmq_test;

        nLLMQConnectionRetryTimeout = 60;

        consensus.llmqTypeChainLocks = Consensus::LLMQ_TEST;

        // Tier two
        nFulfilledRequestExpireTime = 60 * 60; // fulfilled requests expire in 1 hour
    }

    const CCheckpointData& Checkpoints() const
    {
        return data;
    }

};

/**
 * Testnet (v5)
 */
class CTestNetParams : public CChainParams
{
public:
    CTestNetParams()
    {
        strNetworkID = "test";

        genesis = CreateOrganicLifeGenesisBlock("CTEAM PQ Genesis test 1798070400", 1798070400, 2160969, 0x1e0ffff0, 1, 0 * COIN);
        consensus.hashGenesisBlock = genesis.GetHash();
        assert(consensus.hashGenesisBlock == uint256S("0x0000001e2043a69b96e61238b4321b0ce75cd55f01ea0fcee81523dbcf0c8e92"));
        assert(genesis.hashMerkleRoot == uint256S("0x668a0937140cbe9773ebd85e1d252e5af21160d44df50ec7e46c1c4ed1e732c7"));

        consensus.fPowAllowMinDifficultyBlocks = true;
        consensus.fPowNoRetargeting = false;
        consensus.powLimit   = uint256S("0x00000fffffffffffffffffffffffffffffffffffffffffffffffffffffffffff");
        consensus.posLimitV1 = uint256S("0x000000ffffffffffffffffffffffffffffffffffffffffffffffffffffffffff");
        consensus.posLimitV2 = uint256S("0x00000fffffffffffffffffffffffffffffffffffffffffffffffffffffffffff");
        consensus.nBudgetFeeConfirmations = 3;      // (only 8-blocks window for finalization on testnet)
        consensus.nCoinbaseMaturity = 1;
        consensus.nFutureTimeDriftPoW = 600;  // Increased for better tolerance across regions
        consensus.nFutureTimeDriftPoS = 900;  // Increased for better tolerance across regions
        consensus.nMaxMoneyOut = 777777777 * COIN;
        consensus.nPremineReward = ORGANICLIFE_PUBLIC_PREMINE;
        consensus.nBlockSubsidy = 10 * COIN;
        consensus.nMNCollateralAmt = 4000 * COIN;
        // Masternode rewards are only paid after PoS starts (see GetMasternodePayment()).
        consensus.nMNBlockReward = 0 * COIN;
        consensus.nNewMNBlockReward = 6 * COIN;
        consensus.nMNCollateralMinConf = 15;
        consensus.nPQServiceWindow = 240;
        consensus.nProposalEstablishmentTime = 60 * 5;  // at least 5 min old to make it into a budget
        // Testnet is tuned for fast iteration and tiny staking networks.
        consensus.nStakeMinAge = 15 * 60;
        consensus.nStakeMinDepth = 1;
        consensus.nTargetTimespan = 80 * 60;
        consensus.nTargetTimespanV2 = 60 * 60;
        consensus.nTargetSpacing = 30;
        consensus.nBudgetCycleBlocks = BudgetCycleBlocksFromTargetSpacing(consensus.nTargetSpacing); // 14 days
        consensus.nBudgetCycleAmount = GOVERNANCE_CYCLE_BUDGET;
        consensus.nTimeSlotLength = 15;
        consensus.nMaxProposalPayments = GOVERNANCE_MAX_CYCLE_PAYMENTS;

        // spork keys
        consensus.strSporkPubKey.clear();
        consensus.strSporkPubKeyOld = "";
        consensus.nTime_EnforceNewSporkKey = 0;
        consensus.nTime_RejectOldSporkKey = 0;

        // height based activations
        consensus.height_last_invalid_UTXO = -1;

        // Network upgrades
        consensus.vUpgrades[Consensus::BASE_NETWORK].nActivationHeight =
                Consensus::NetworkUpgrade::ALWAYS_ACTIVE;
        consensus.vUpgrades[Consensus::UPGRADE_TESTDUMMY].nActivationHeight =
                Consensus::NetworkUpgrade::NO_ACTIVATION_HEIGHT;

        consensus.vUpgrades[Consensus::UPGRADE_POS].nActivationHeight           = 40;
        consensus.vUpgrades[Consensus::UPGRADE_POS_V2].nActivationHeight        = Consensus::NetworkUpgrade::ALWAYS_ACTIVE;
        consensus.vUpgrades[Consensus::UPGRADE_BIP65].nActivationHeight         = Consensus::NetworkUpgrade::ALWAYS_ACTIVE;
        consensus.vUpgrades[Consensus::UPGRADE_V3_4].nActivationHeight          = Consensus::NetworkUpgrade::ALWAYS_ACTIVE;
        consensus.vUpgrades[Consensus::UPGRADE_V4_0].nActivationHeight          = Consensus::NetworkUpgrade::ALWAYS_ACTIVE;
        consensus.vUpgrades[Consensus::UPGRADE_V5_0].nActivationHeight          = Consensus::NetworkUpgrade::ALWAYS_ACTIVE;
        consensus.vUpgrades[Consensus::UPGRADE_V5_2].nActivationHeight          = Consensus::NetworkUpgrade::ALWAYS_ACTIVE;
        consensus.vUpgrades[Consensus::UPGRADE_V5_3].nActivationHeight          = Consensus::NetworkUpgrade::ALWAYS_ACTIVE;
        consensus.vUpgrades[Consensus::UPGRADE_V5_5].nActivationHeight          = Consensus::NetworkUpgrade::ALWAYS_ACTIVE;
        consensus.vUpgrades[Consensus::UPGRADE_V5_6].nActivationHeight          = Consensus::NetworkUpgrade::ALWAYS_ACTIVE;
        consensus.vUpgrades[Consensus::UPGRADE_V6_0].nActivationHeight          = Consensus::NetworkUpgrade::ALWAYS_ACTIVE;
        consensus.vUpgrades[Consensus::UPGRADE_V6_1_GOV].nActivationHeight      = Consensus::NetworkUpgrade::ALWAYS_ACTIVE;
        consensus.vUpgrades[Consensus::UPGRADE_PQ].nActivationHeight           = 1;
        consensus.vUpgrades[Consensus::UPGRADE_PQ_MASTERNODES].nActivationHeight = 3000;
        consensus.vUpgrades[Consensus::UPGRADE_PQ_SERVICE].nActivationHeight = 3000;

        /**
         * The message start string is designed to be unlikely to occur in normal data.
         * The characters are rarely used upper ASCII, not valid as UTF-8, and produce
         * a large 4-byte int at any alignment.
         */
        pchMessageStart[0] = 0x38;
        pchMessageStart[1] = 0x99;
        pchMessageStart[2] = 0x9e;
        pchMessageStart[3] = 0x26;
        nDefaultPort = 25176;

        // Seed nodes (bootstrap).

        base58Prefixes[PUBKEY_ADDRESS] = {0xF0, 0x38, 0x99, 0x9E, 0x26};
        base58Prefixes[SCRIPT_ADDRESS] = {0xF1, 0x38, 0x99, 0x9E, 0x26};
        base58Prefixes[STAKING_ADDRESS] = {0xF2, 0x38, 0x99, 0x9E, 0x26};
        base58Prefixes[EXCHANGE_ADDRESS] = {0xF3, 0x38, 0x99, 0x9E, 0x26};
        base58Prefixes[SECRET_KEY] = {0xF4, 0x38, 0x99, 0x9E, 0x26};
        base58Prefixes[EXT_PUBLIC_KEY] = {0xF5, 0x38, 0x99, 0x9E, 0x26};
        base58Prefixes[EXT_SECRET_KEY] = {0xF6, 0x38, 0x99, 0x9E, 0x26};
        // Testnet BIP44 coin type is '1' (all coins' testnet default)
        base58Prefixes[EXT_COIN_TYPE] = {0xB8, 0x99, 0x9E, 0x26};

        // Fixed seeds are not needed while the bootstrap peers above are available.

        fRequireStandard = false;

        // Sapling - use "tolc" prefixes for testnet to distinguish from mainnet
        bech32HRPs[SAPLING_PAYMENT_ADDRESS]      = "tcteam";
        bech32HRPs[SAPLING_FULL_VIEWING_KEY]     = "tcteamviews";
        bech32HRPs[SAPLING_INCOMING_VIEWING_KEY] = "tcteamivks";
        bech32HRPs[SAPLING_EXTENDED_SPEND_KEY]   = "cteam-secret-spending-key-test";
        bech32HRPs[SAPLING_EXTENDED_FVK]         = "tcteamxviews";

        bech32HRPs[BLS_SECRET_KEY]               = "cteam-bls-sk-test";
        bech32HRPs[BLS_PUBLIC_KEY]               = "cteam-bls-pk-test";

        // long living quorum params
        consensus.llmqs[Consensus::LLMQ_50_60] = llmq50_60;
        consensus.llmqs[Consensus::LLMQ_400_60] = llmq400_60;
        consensus.llmqs[Consensus::LLMQ_400_85] = llmq400_85;
        consensus.llmqs[Consensus::LLMQ_TEST] = llmq_test;

        nLLMQConnectionRetryTimeout = 60;

        consensus.llmqTypeChainLocks = Consensus::LLMQ_TEST;

        // Tier two
        nFulfilledRequestExpireTime = 60 * 60; // fulfilled requests expire in 1 hour
    }

    const CCheckpointData& Checkpoints() const
    {
        return dataTestnet;
    }
};

/**
 * Regression test
 */
class CRegTestParams : public CChainParams
{
public:
    CRegTestParams()
    {
        strNetworkID = "regtest";

        genesis = CreateGenesisBlock(1798070400, 1, 0x207fffff, 1, 0 * COIN);
        consensus.hashGenesisBlock = genesis.GetHash();
        assert(consensus.hashGenesisBlock == uint256S("0x1c3a86b7577becef534f0a956e2f7392d5d876192bf618d3c6acfbbfdb254e9c"));
        assert(genesis.hashMerkleRoot == uint256S("0xd24474a98f12477496a1b9552f9516741f1fb573af58ef8758beead9ec91cb2f"));

        consensus.fPowAllowMinDifficultyBlocks = true;
        consensus.fPowNoRetargeting = true;
        consensus.powLimit   = uint256S("0x7fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff");
        consensus.posLimitV1 = uint256S("0x000000ffffffffffffffffffffffffffffffffffffffffffffffffffffffffff");
        consensus.posLimitV2 = uint256S("0x00000fffffffffffffffffffffffffffffffffffffffffffffffffffffffffff");
        consensus.nBudgetCycleBlocks = 144;         // approx 10 cycles per day
        consensus.nBudgetFeeConfirmations = 3;      // (only 8-blocks window for finalization on regtest)
        consensus.nCoinbaseMaturity = 100;
        consensus.nFutureTimeDriftPoW = 7200;
        consensus.nFutureTimeDriftPoS = 180;
        consensus.nMaxMoneyOut = 777777777 * COIN;
        consensus.nMNCollateralAmt = 100 * COIN;
        consensus.nMNBlockReward = 0 * COIN;
        consensus.nNewMNBlockReward = 6 * COIN;
        consensus.nMNCollateralMinConf = 1;
        consensus.nPQServiceWindow = 24;
        consensus.nProposalEstablishmentTime = 60 * 5;  // at least 5 min old to make it into a budget
        consensus.nStakeMinAge = 0;
        consensus.nStakeMinDepth = 20;
        consensus.nTargetTimespan = 80 * 60;
        consensus.nTargetTimespanV2 = 60 * 60;
        consensus.nTargetSpacing = 120;
        consensus.nBudgetCycleAmount = GOVERNANCE_CYCLE_BUDGET;
        consensus.nTimeSlotLength = 15;
        consensus.nMaxProposalPayments = 20;

        /* Spork Key for RegTest:
        WIF private key: 932HEevBSujW2ud7RfB1YF91AFygbBRQj3de3LyaCRqNzKKgWXi
        private key hex: bd4960dcbd9e7f2223f24e7164ecb6f1fe96fc3a416f5d3a830ba5720c84b8ca
        Address: yCvUVd72w7xpimf981m114FSFbmAmne7j9
        */
        consensus.strSporkPubKey.clear();
        consensus.strSporkPubKeyOld = "";
        consensus.nTime_EnforceNewSporkKey = 0;
        consensus.nTime_RejectOldSporkKey = 0;

        // height based activations
        consensus.height_last_invalid_UTXO = -1;

        // Network upgrades
        consensus.vUpgrades[Consensus::BASE_NETWORK].nActivationHeight =
                Consensus::NetworkUpgrade::ALWAYS_ACTIVE;
        consensus.vUpgrades[Consensus::UPGRADE_TESTDUMMY].nActivationHeight =
                Consensus::NetworkUpgrade::NO_ACTIVATION_HEIGHT;
        consensus.vUpgrades[Consensus::UPGRADE_POS].nActivationHeight           = 251;
        consensus.vUpgrades[Consensus::UPGRADE_POS_V2].nActivationHeight        = 251;
        consensus.vUpgrades[Consensus::UPGRADE_BIP65].nActivationHeight         =
                Consensus::NetworkUpgrade::ALWAYS_ACTIVE;
        consensus.vUpgrades[Consensus::UPGRADE_V3_4].nActivationHeight          = 251;
        consensus.vUpgrades[Consensus::UPGRADE_V4_0].nActivationHeight          =
                Consensus::NetworkUpgrade::ALWAYS_ACTIVE;
        consensus.vUpgrades[Consensus::UPGRADE_V5_0].nActivationHeight          = 300;
        consensus.vUpgrades[Consensus::UPGRADE_V5_2].nActivationHeight          = 300;
        consensus.vUpgrades[Consensus::UPGRADE_V5_3].nActivationHeight          = 251;
        consensus.vUpgrades[Consensus::UPGRADE_V5_5].nActivationHeight          = 576;
        consensus.vUpgrades[Consensus::UPGRADE_V5_6].nActivationHeight          = 1000;
        consensus.vUpgrades[Consensus::UPGRADE_V6_0].nActivationHeight =
                Consensus::NetworkUpgrade::NO_ACTIVATION_HEIGHT;
        consensus.vUpgrades[Consensus::UPGRADE_V6_1_GOV].nActivationHeight =
                Consensus::NetworkUpgrade::ALWAYS_ACTIVE;
        consensus.vUpgrades[Consensus::UPGRADE_PQ].nActivationHeight =
                Consensus::NetworkUpgrade::ALWAYS_ACTIVE;
        consensus.vUpgrades[Consensus::UPGRADE_PQ_MASTERNODES].nActivationHeight = Consensus::NetworkUpgrade::NO_ACTIVATION_HEIGHT;
        consensus.vUpgrades[Consensus::UPGRADE_PQ_SERVICE].nActivationHeight = Consensus::NetworkUpgrade::NO_ACTIVATION_HEIGHT;

        /**
         * The message start string is designed to be unlikely to occur in normal data.
         * The characters are rarely used upper ASCII, not valid as UTF-8, and produce
         * a large 4-byte int at any alignment.
         */
        pchMessageStart[0] = 0xd2;
        pchMessageStart[1] = 0x5b;
        pchMessageStart[2] = 0x26;
        pchMessageStart[3] = 0xf8;
        nDefaultPort = 19346;

        base58Prefixes[PUBKEY_ADDRESS] = {0xF0, 0xD2, 0x5B, 0x26, 0xF8};
        base58Prefixes[SCRIPT_ADDRESS] = {0xF1, 0xD2, 0x5B, 0x26, 0xF8};
        base58Prefixes[STAKING_ADDRESS] = {0xF2, 0xD2, 0x5B, 0x26, 0xF8};
        base58Prefixes[EXCHANGE_ADDRESS] = {0xF3, 0xD2, 0x5B, 0x26, 0xF8};
        base58Prefixes[SECRET_KEY] = {0xF4, 0xD2, 0x5B, 0x26, 0xF8};
        base58Prefixes[EXT_PUBLIC_KEY] = {0xF5, 0xD2, 0x5B, 0x26, 0xF8};
        base58Prefixes[EXT_SECRET_KEY] = {0xF6, 0xD2, 0x5B, 0x26, 0xF8};
        // Testnet BIP44 coin type is '1' (all coins' testnet default)
        base58Prefixes[EXT_COIN_TYPE] = {0xD2, 0x5B, 0x26, 0xF8};

        // Reject non-standard transactions by default
        fRequireStandard = true;

        // Sapling - use "rolc" prefixes for regtest to distinguish from mainnet/testnet
        bech32HRPs[SAPLING_PAYMENT_ADDRESS]      = "rcteam";
        bech32HRPs[SAPLING_FULL_VIEWING_KEY]     = "rcteamviews";
        bech32HRPs[SAPLING_INCOMING_VIEWING_KEY] = "rcteamivks";
        bech32HRPs[SAPLING_EXTENDED_SPEND_KEY]   = "cteam-secret-spending-key-regtest";
        bech32HRPs[SAPLING_EXTENDED_FVK]         = "rcteamxviews";

        bech32HRPs[BLS_SECRET_KEY]               = "cteam-bls-sk-regtest";
        bech32HRPs[BLS_PUBLIC_KEY]               = "cteam-bls-pk-regtest";

        // long living quorum params
        consensus.llmqs[Consensus::LLMQ_TEST] = llmq_test;
        nLLMQConnectionRetryTimeout = 10;

        consensus.llmqTypeChainLocks = Consensus::LLMQ_TEST;

        // Tier two
        nFulfilledRequestExpireTime = 60 * 60; // fulfilled requests expire in 1 hour
    }

    const CCheckpointData& Checkpoints() const
    {
        return dataRegtest;
    }
};

static std::unique_ptr<CChainParams> globalChainParams;

const CChainParams &Params()
{
    assert(globalChainParams);
    return *globalChainParams;
}

std::unique_ptr<CChainParams> CreateChainParams(const std::string& chain)
{
    if (chain == CBaseChainParams::MAIN)
        return std::unique_ptr<CChainParams>(new CMainParams());
    else if (chain == CBaseChainParams::TESTNET)
        return std::unique_ptr<CChainParams>(new CTestNetParams());
    else if (chain == CBaseChainParams::REGTEST)
        return std::unique_ptr<CChainParams>(new CRegTestParams());
    throw std::runtime_error(strprintf("%s: Unknown chain %s.", __func__, chain));
}

void SelectParams(const std::string& network)
{
    SelectBaseParams(network);
    globalChainParams = CreateChainParams(network);
}

void UpdateNetworkUpgradeParameters(Consensus::UpgradeIndex idx, int nActivationHeight)
{
    globalChainParams->UpdateNetworkUpgradeParameters(idx, nActivationHeight);
}
