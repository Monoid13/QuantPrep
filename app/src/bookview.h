#pragma once

#include "quantcore/orderbook.hpp"

#include <QVariantMap>

#include <string>
#include <vector>

// What an order-book question shows besides its text, for BookLadder.qml:
// { bids: [{ price, size }], asks: [...] (best first), tape: [{ price, size, side: "B"/"S" }], events: [...],
//   maxSize }. Plain values only, so it can be saved as JSON.
QVariantMap bookSnapshot(const qp::OrderBook& book, const std::vector<qp::TapePrint>& tape,
                         const std::vector<std::string>& events);
