#include "quantcore/etfsim.hpp"

#include <algorithm>
#include <cstdlib>

namespace qp {

namespace {
constexpr int kEtfHalfSpread = 3;
}

void EtfSim::start(Random& rng)
{
    static const std::vector<std::string> tickers = {"ALPH", "BRVO", "CHRL", "DLTA", "ECHO", "FXTR", "GOLF", "HTLS", "INDG", "JULT"};
    std::vector<std::string> pool = tickers;
    rng.shuffle(pool.begin(), pool.end());
    int fair2 = 0;
    for (int i = 0; i < kStocks; ++i) {
        names_[static_cast<std::size_t>(i)] = pool[static_cast<std::size_t>(i)];
        mids_[static_cast<std::size_t>(i)] = rng.uniformInt(1500, 9000);
        halfSpread_[static_cast<std::size_t>(i)] = rng.uniformInt(1, 2);
        fair2 += 2 * mids_[static_cast<std::size_t>(i)];
    }
    names_[kEtf] = "ETF";
    etfMid2_ = fair2;
    etfOffset_ = 0;
    positions_.fill(0);
    cash_ = 0;
    trades_ = 0;
    ticks_ = 0;
}

void EtfSim::tick(Random& rng)
{
    ++ticks_;
    for (int i = 0; i < kStocks; ++i) {
        int& m = mids_[static_cast<std::size_t>(i)];
        if (rng.chance(0.35))
            m += rng.chance(0.5) ? 1 : -1;
        if (rng.chance(0.012)) { // news: a sharp move the ETF has to catch up with
            const int sign = rng.chance(0.5) ? 1 : -1;
            m += sign * rng.uniformInt(10, 40);
        }
        m = std::max(500, m);
    }
    // The ETF market maker re-centres on the stocks now and then; in between, its quote is stale.
    if (rng.chance(0.22)) {
        int fair2 = 0;
        for (int m : mids_)
            fair2 += 2 * m;
        etfMid2_ = fair2;
        if (etfOffset_ != 0 && rng.chance(0.35))
            etfOffset_ = 0;
    }
    // Occasionally it mis-prices on its own (a large order, a fat finger).
    if (etfOffset_ == 0 && rng.chance(0.008)) {
        const int sign = rng.chance(0.5) ? 1 : -1;
        etfOffset_ = sign * rng.uniformInt(8, 20);
    }
}

EtfSim::Quote EtfSim::quote(int instrument) const
{
    if (instrument == kEtf) {
        const int mid = etfMid2_ / 2 + etfOffset_;
        return {mid - kEtfHalfSpread, mid + kEtfHalfSpread + etfMid2_ % 2};
    }
    const int m = mids_[static_cast<std::size_t>(instrument)];
    const int h = halfSpread_[static_cast<std::size_t>(instrument)];
    return {m - h, m + h};
}

EtfSim::Quote EtfSim::basket() const
{
    Quote b;
    for (int i = 0; i < kStocks; ++i) {
        b.bid += quote(i).bid;
        b.ask += quote(i).ask;
    }
    return b;
}

bool EtfSim::trade(int instrument, bool buy)
{
    if (instrument < 0 || instrument >= kInstruments)
        return false;
    int& pos = positions_[static_cast<std::size_t>(instrument)];
    const int next = pos + (buy ? 1 : -1);
    if (std::abs(next) > kPositionLimit)
        return false;
    const Quote q = quote(instrument);
    cash_ += buy ? -q.ask : q.bid;
    pos = next;
    ++trades_;
    return true;
}

double EtfSim::pnlAtMid() const
{
    double value = static_cast<double>(cash_);
    for (int i = 0; i < kInstruments; ++i)
        value += positions_[static_cast<std::size_t>(i)] * quote(i).mid2() / 2.0;
    return value;
}

double EtfSim::pnlIfClosed() const
{
    double value = static_cast<double>(cash_);
    for (int i = 0; i < kInstruments; ++i) {
        const int pos = positions_[static_cast<std::size_t>(i)];
        const Quote q = quote(i);
        value += pos > 0 ? pos * q.bid : pos * q.ask;
    }
    return value;
}

} // namespace qp
