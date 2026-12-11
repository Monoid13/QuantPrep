#include "statsstore.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <QStandardPaths>

#include <algorithm>
#include <limits>

namespace {
constexpr int kMaxEntriesPerGame = 500;
}

StatsStore::StatsStore(QObject* parent)
    : QObject(parent)
{
    load();
}

QString StatsStore::filePath() const
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir + QStringLiteral("/stats.json");
}

void StatsStore::load()
{
    QFile file(filePath());
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    games_ = doc.object().value(QStringLiteral("games")).toObject();
}

void StatsStore::save() const
{
    QSaveFile file(filePath());
    if (!file.open(QIODevice::WriteOnly))
        return;
    QJsonObject root;
    root[QStringLiteral("version")] = 1;
    root[QStringLiteral("games")] = games_;
    file.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
    file.commit();
}

bool StatsStore::record(const QString& game, double score, const QVariantMap& details)
{
    const bool newBest = !hasScores(game) || score > best(game);

    QJsonArray entries = games_.value(game).toArray();
    QJsonObject entry;
    entry[QStringLiteral("score")] = score;
    entry[QStringLiteral("at")] = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    if (!details.isEmpty())
        entry[QStringLiteral("details")] = QJsonObject::fromVariantMap(details);
    entries.append(entry);
    while (entries.size() > kMaxEntriesPerGame)
        entries.removeFirst();
    games_[game] = entries;

    save();
    ++revision_;
    emit changed();
    return newBest;
}

bool StatsStore::hasScores(const QString& game) const
{
    return !games_.value(game).toArray().isEmpty();
}

double StatsStore::best(const QString& game) const
{
    const QJsonArray entries = games_.value(game).toArray();
    if (entries.isEmpty())
        return 0.0;
    double result = -std::numeric_limits<double>::infinity();
    for (const QJsonValue& v : entries)
        result = std::max(result, v.toObject().value(QStringLiteral("score")).toDouble());
    return result;
}

double StatsStore::average(const QString& game, int lastN) const
{
    const QJsonArray entries = games_.value(game).toArray();
    if (entries.isEmpty())
        return 0.0;
    const int count = std::min<int>(std::max(1, lastN), entries.size());
    double sum = 0.0;
    for (int i = entries.size() - count; i < entries.size(); ++i)
        sum += entries.at(i).toObject().value(QStringLiteral("score")).toDouble();
    return sum / count;
}

int StatsStore::plays(const QString& game) const
{
    return games_.value(game).toArray().size();
}

QVariantList StatsStore::recentScores(const QString& game, int limit) const
{
    const QJsonArray entries = games_.value(game).toArray();
    QVariantList list;
    const int start = std::max<int>(0, entries.size() - std::max(1, limit));
    for (int i = start; i < entries.size(); ++i)
        list << entries.at(i).toObject().value(QStringLiteral("score")).toDouble();
    return list;
}

void StatsStore::reload()
{
    games_ = QJsonObject();
    load();
    ++revision_;
    emit changed();
}

void StatsStore::clear(const QString& game)
{
    if (game.isEmpty())
        games_ = QJsonObject();
    else
        games_.remove(game);
    save();
    ++revision_;
    emit changed();
}
