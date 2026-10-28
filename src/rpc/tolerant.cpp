// Copyright (c) 2026 The Bitcoin Tolerant developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

// Bitcoin Tolerant V2 -- gettolerantpricing (Phase 1e).
//
// The deliverable of V2 is a reference price for block space, not a filter.
// A price other operators, pools and analysts can compare against must be
// machine-readable, and it must report verdicts even when nothing is
// condemned. This RPC is read-only: it never changes node state or policy.
// See doc/tolerant-v2-pricing.md section 8.

#include <kernel/mempool_entry.h>
#include <node/context.h>
#include <node/tolerant_pricing.h>
#include <node/tolerant_reference_rate.h>
#include <node/tolerant_template.h>
#include <policy/feerate.h>
#include <rpc/protocol.h>
#include <rpc/server.h>
#include <rpc/server_util.h>
#include <rpc/util.h>
#include <sync.h>
#include <txmempool.h>
#include <univalue.h>

#include <optional>
#include <string>

using node::NodeContext;

namespace {

//! Fee rates are reported in sat/vB, matching how the fee market talks.
UniValue SatPerVB(const CFeeRate& rate)
{
    return UniValue{static_cast<double>(rate.GetFeePerK()) / 1000.0};
}

const TolerantChainMonitor& EnsureTolerantMonitor(const NodeContext& node)
{
    if (!node.tolerant_chain_monitor) {
        throw JSONRPCError(RPC_MISC_ERROR,
            "Bitcoin Tolerant V2 is disabled. Start the node with -tolerantv2=1 to track the reference rate.");
    }
    return *node.tolerant_chain_monitor;
}

} // namespace

static RPCMethod gettolerantpricing()
{
    return RPCMethod{
        "gettolerantpricing",
        "Returns Bitcoin Tolerant V2's honest blockspace reference price and, optionally, how a mempool\n"
        "transaction is priced against it.\n"
        "\nThe reference rate is the recency-weighted fee rate of recently CONFIRMED blocks (half-life\n"
        "-tolerantreferenceblocks), floored at -minrelaytxfee. It is read from block undo data, never from\n"
        "the local mempool. Data bytes are priced at full weight (the witness discount removed); monetary\n"
        "bytes are never multiplied. Read-only: this never rejects, excludes or reorders anything.\n"
        "Requires -tolerantv2=1.\n",
        {
            {"txid", RPCArg::Type::STR_HEX, RPCArg::Optional::OMITTED, "A mempool transaction to price against the reference rate"},
        },
        RPCResult{
            RPCResult::Type::OBJ, "", "",
            {
                {RPCResult::Type::NUM, "reference_rate", "Current reference rate, in sat/vB"},
                {RPCResult::Type::NUM, "floor", "Floor under the reference rate (-minrelaytxfee), in sat/vB"},
                {RPCResult::Type::BOOL, "reliable", "False while warming up (too few blocks observed to draw verdicts)"},
                {RPCResult::Type::NUM, "blocks_observed", "Connected blocks fed into the tracker since startup"},
                {RPCResult::Type::NUM, "half_life_blocks", "Half-life of the recency weighting, in blocks"},
                {RPCResult::Type::STR, "mode", "Template pricing mode: observe or market"},
                {RPCResult::Type::OBJ, "last_template", /*optional=*/true, "The most recent block template this node built",
                {
                    {RPCResult::Type::NUM, "height", "Height of the template"},
                    {RPCResult::Type::NUM, "reference_rate", "Reference rate used, in sat/vB"},
                    {RPCResult::Type::BOOL, "applied", "True if hidden-subsidy chunks were left out (market mode, reliable rate)"},
                    {RPCResult::Type::NUM, "chunks_flagged", "Chunks that use the witness discount and pay below the reference rate"},
                    {RPCResult::Type::NUM, "txs_flagged", "Transactions in those chunks"},
                    {RPCResult::Type::NUM, "fees_flagged", "Their fees, in satoshis: what leaving them out gives up"},
                }},
                {RPCResult::Type::OBJ, "tx", /*optional=*/true, "Only present if txid was given",
                {
                    {RPCResult::Type::STR_HEX, "txid", "The transaction id"},
                    {RPCResult::Type::STR, "classification", "MONETARY, SMALL_COMMITMENT, OP_RETURN_DATA, WITNESS_DATA, UTXO_BLOAT or MIXED"},
                    {RPCResult::Type::NUM, "vsize", "Virtual size, as consensus counts it (witness discounted)"},
                    {RPCResult::Type::NUM, "economic_vsize", "Virtual size with data bytes priced at full weight"},
                    {RPCResult::Type::NUM, "data_bytes", "Arbitrary-data bytes detected (OP_RETURN + script envelopes)"},
                    {RPCResult::Type::NUM, "witness_data_bytes", "Of which carried in witness locations (discounted today)"},
                    {RPCResult::Type::NUM, "output_count", "Number of outputs (scored only, never priced)"},
                    {RPCResult::Type::NUM, "dust_outputs", "Number of dust outputs"},
                    {RPCResult::Type::NUM, "fee", "Fee actually paid, in satoshis"},
                    {RPCResult::Type::NUM, "normal_feerate", "fee / vsize, in sat/vB"},
                    {RPCResult::Type::NUM, "as_if_feerate", "fee / economic_vsize, in sat/vB"},
                    {RPCResult::Type::NUM, "required_fee", "economic_vsize x reference_rate, in satoshis"},
                    {RPCResult::Type::BOOL, "hidden_subsidy", "True if the transaction uses the witness discount and as_if_feerate is below the reference rate. Never true for payments or OP_RETURN, which pay full weight"},
                    {RPCResult::Type::STR, "verdict", "honest, hidden-subsidy, or warming-up (no verdict drawn yet)"},
                }},
            }},
        RPCExamples{
            HelpExampleCli("gettolerantpricing", "") +
            HelpExampleCli("gettolerantpricing", "\"mytxid\"") +
            HelpExampleRpc("gettolerantpricing", "\"mytxid\"")
        },
        [&](const RPCMethod& self, const JSONRPCRequest& request) -> UniValue
        {
            const NodeContext& node = EnsureAnyNodeContext(request.context);
            const TolerantChainMonitor& monitor = EnsureTolerantMonitor(node);
            const TolerantReferenceSnapshot snap = monitor.GetSnapshot();

            UniValue result{UniValue::VOBJ};
            result.pushKV("reference_rate", SatPerVB(snap.reference_rate));
            result.pushKV("floor", SatPerVB(snap.floor));
            result.pushKV("reliable", snap.reliable);
            result.pushKV("blocks_observed", snap.blocks_observed);
            result.pushKV("half_life_blocks", snap.half_life_blocks);
            result.pushKV("mode", TolerantPricingModeToString(monitor.Mode()));
            if (const auto t = monitor.LastTemplate()) {
                UniValue tmpl{UniValue::VOBJ};
                tmpl.pushKV("height", t->height);
                tmpl.pushKV("reference_rate", SatPerVB(t->reference_rate));
                tmpl.pushKV("applied", t->applied);
                tmpl.pushKV("chunks_flagged", t->chunks_flagged);
                tmpl.pushKV("txs_flagged", t->txs_flagged);
                tmpl.pushKV("fees_flagged", t->fees_flagged);
                result.pushKV("last_template", std::move(tmpl));
            }

            if (request.params[0].isNull()) return result;

            const Txid txid{Txid::FromUint256(ParseHashV(request.params[0], "txid"))};
            const CTxMemPool& mempool = EnsureMemPool(node);
            CTransactionRef tx;
            CAmount fee{0};
            {
                // Released before EvaluateTransaction, which takes cs_main
                // then mempool.cs; holding mempool.cs here would invert that order.
                LOCK(mempool.cs);
                const auto it = mempool.GetIter(txid);
                if (!it) throw JSONRPCError(RPC_INVALID_ADDRESS_OR_KEY, "Transaction not in mempool");
                tx = (*it)->GetSharedTx();
                fee = (*it)->GetFee();
            }

            const std::optional<TolerantMempoolVerdict> v = monitor.EvaluateTransaction(*tx, fee);
            if (!v) {
                throw JSONRPCError(RPC_MISC_ERROR, "Transaction inputs are no longer available (confirmed or replaced meanwhile)");
            }

            const auto& a = v->analysis;
            const auto& r = v->pricing;
            UniValue txobj{UniValue::VOBJ};
            txobj.pushKV("txid", txid.GetHex());
            txobj.pushKV("classification", TolerantDataClassToString(a.classification));
            txobj.pushKV("vsize", a.tx_vbytes);
            txobj.pushKV("economic_vsize", a.economic_vbytes);
            txobj.pushKV("data_bytes", a.data_bytes);
            txobj.pushKV("witness_data_bytes", a.witness_bytes);
            txobj.pushKV("output_count", a.output_count);
            txobj.pushKV("dust_outputs", a.dust_outputs);
            txobj.pushKV("fee", r.actual_fee);
            txobj.pushKV("normal_feerate", SatPerVB(r.normal_feerate));
            txobj.pushKV("as_if_feerate", SatPerVB(r.as_if_feerate));
            txobj.pushKV("required_fee", r.required_fee);
            txobj.pushKV("hidden_subsidy", r.hidden_subsidy);
            txobj.pushKV("verdict", v->Verdict());
            result.pushKV("tx", std::move(txobj));
            return result;
        },
    };
}

//! Phase 2 scaffold: independent verification of a governance savings lock.
//! Today this only validates argument shape and returns a draft status.
//! Full checks (gettxout, descriptor/CLTV, BIP-322) land with Safe Hodling
//! governance vaults. See doc/tolerant-governance.md.
static RPCMethod verifygovlock()
{
    return RPCMethod{
        "verifygovlock",
        "Verify a governance-by-savings lock for a proposal (draft).\n"
        "\nPhase 2 goal: confirm an unspent outpoint matches a published\n"
        "descriptor/script with a CLTV unlock, and that a BIP-322 (or equivalent)\n"
        "signature proves control for proposalRef. Phase 0–1 still use Safe Hodling\n"
        "PoSD receipts; this RPC is not yet a complete verifier.\n",
        {
            {"proposal_ref", RPCArg::Type::STR, RPCArg::Optional::NO, "Stable proposal id (proposalRef)"},
            {"txid", RPCArg::Type::STR_HEX, RPCArg::Optional::OMITTED, "Funding transaction id"},
            {"vout", RPCArg::Type::NUM, RPCArg::Optional::OMITTED, "Output index"},
            {"descriptor", RPCArg::Type::STR, RPCArg::Optional::OMITTED, "Output descriptor or hex script"},
            {"bip322_sig", RPCArg::Type::STR, RPCArg::Optional::OMITTED, "BIP-322 signature (hex or base64)"},
        },
        RPCResult{
            RPCResult::Type::OBJ, "", "",
            {
                {RPCResult::Type::STR, "status", "draft | invalid_args | verified (verified not yet implemented)"},
                {RPCResult::Type::STR, "proposal_ref", "Echo of proposal_ref"},
                {RPCResult::Type::STR, "detail", "Human-readable status"},
            },
        },
        RPCExamples{
            HelpExampleCli("verifygovlock", "\"2026-10-28-fee-floor\"") +
            HelpExampleRpc("verifygovlock", "\"2026-10-28-fee-floor\"")
        },
        [&](const RPCHelpMan& self, const JSONRPCRequest& request) -> UniValue {
            const std::string proposal_ref = request.params[0].get_str();
            if (proposal_ref.empty() || proposal_ref.size() > 128) {
                throw JSONRPCError(RPC_INVALID_PARAMETER, "proposal_ref must be 1..128 characters");
            }

            UniValue result{UniValue::VOBJ};
            result.pushKV("proposal_ref", proposal_ref);

            const bool has_utxo = !request.params[1].isNull() && !request.params[2].isNull();
            if (!has_utxo) {
                result.pushKV("status", "draft");
                result.pushKV("detail",
                    "Lock outpoint not provided. Phase 2 will require txid+vout, descriptor, and a control proof. "
                    "Until then use a Safe Hodling PoSD receipt (see doc/tolerant-governance.md).");
                return result;
            }

            result.pushKV("status", "draft");
            result.pushKV("detail",
                "Arguments accepted; on-chain and BIP-322 verification is not implemented yet "
                "(governance by savings remains a design draft).");
            return result;
        },
    };
}

void RegisterTolerantRPCCommands(CRPCTable& t)
{
    static const CRPCCommand commands[]{
        {"tolerant", &gettolerantpricing},
        {"tolerant", &verifygovlock},
    };
    for (const auto& c : commands) {
        t.appendCommand(c.name, &c);
    }
}
