#include "bookview.h"

#include <QStringList>
#include <QVariantList>

#include <algorithm>

QVariantMap bookSnapshot(const qp::OrderBook& book, const std::vector<qp::TapePrint>& tape,
                         const std::vector<std::string>& events)
{
    int maxSize = 1;
    const auto levels = [&maxSize](const std::vector<qp::BookLevel>& side) {
        QVariantList list;
        for (const qp::BookLevel& l : side) {
            maxSize = std::max(maxSize, l.size);
            list << QVariantMap{
                {QStringLiteral("price"), QString::fromStdString(qp::formatCents(l.price))},
                {QStringLiteral("size"), l.size},
            };
        }
        return list;
    };
    QVariantList prints;
    for (const qp::TapePrint& t : tape)
        prints << QVariantMap{
            {QStringLiteral("price"), QString::fromStdString(qp::formatCents(t.price))},
            {QStringLiteral("size"), t.size},
            {QStringLiteral("side"), t.buyerInitiated ? QStringLiteral("B") : QStringLiteral("S")},
        };
    QStringList eventList;
    for (const std::string& e : events)
        eventList << QString::fromStdString(e);
    QVariantMap map;
    map[QStringLiteral("bids")] = levels(book.bids);
    map[QStringLiteral("asks")] = levels(book.asks);
    map[QStringLiteral("tape")] = prints;
    map[QStringLiteral("events")] = eventList;
    map[QStringLiteral("maxSize")] = maxSize;
    return map;
}
