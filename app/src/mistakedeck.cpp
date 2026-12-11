#include "mistakedeck.h"

#include "bookview.h"
#include "dayclock.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlEngine>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QtDebug>

#include <algorithm>
#include <cmath>
#include <set>

namespace {
const QString kFormat = QStringLiteral("quantprep-review");
constexpr int kVersion = 1;
const QString kCollectKey = QStringLiteral("review/collect");

QString kindName(qp::DrillKind kind)
{
    switch (kind) {
    case qp::DrillKind::Choice: return QStringLiteral("choice");
    case qp::DrillKind::Integer: return QStringLiteral("integer");
    case qp::DrillKind::Estimate: break;
    }
    return QStringLiteral("estimate");
}

QString iso(int day)
{
    return QString::fromStdString(qp::isoDate(day));
}
} // namespace

MistakeDeck* MistakeDeck::instance()
{
    static MistakeDeck* deck = new MistakeDeck;
    return deck;
}

MistakeDeck* MistakeDeck::create(QQmlEngine*, QJSEngine*)
{
    MistakeDeck* deck = instance();
    QQmlEngine::setObjectOwnership(deck, QQmlEngine::CppOwnership);
    return deck;
}

MistakeDeck::MistakeDeck(QObject* parent)
    : QObject(parent)
{
    collecting_ = QSettings().value(kCollectKey, true).toBool();
    load();
}

QString MistakeDeck::filePath() const
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir + QStringLiteral("/review.json");
}

void MistakeDeck::setCollecting(bool on)
{
    if (on == collecting_)
        return;
    collecting_ = on;
    QSettings().setValue(kCollectKey, on);
    emit collectingChanged();
}

bool MistakeDeck::fromJson(const QJsonObject& obj, int today, Card* card)
{
    Card c;
    c.id = obj.value(QStringLiteral("id")).toString();
    c.prompt = obj.value(QStringLiteral("prompt")).toString();
    if (c.id.isEmpty() || c.prompt.trimmed().isEmpty())
        return false;
    const QString kind = obj.value(QStringLiteral("kind")).toString();
    if (kind == QLatin1String("choice"))
        c.kind = qp::DrillKind::Choice;
    else if (kind == QLatin1String("integer"))
        c.kind = qp::DrillKind::Integer;
    else if (kind == QLatin1String("estimate"))
        c.kind = qp::DrillKind::Estimate;
    else
        return false;
    for (const QJsonValue& v : obj.value(QStringLiteral("choices")).toArray())
        c.choices << v.toString();
    c.correct = obj.value(QStringLiteral("correct")).toInt(-1);
    if (c.kind == qp::DrillKind::Choice && (c.choices.size() < 2 || c.correct < 0 || c.correct >= c.choices.size()))
        return false;
    c.value = obj.value(QStringLiteral("value")).toDouble();
    c.tight = obj.value(QStringLiteral("tight")).toDouble();
    c.loose = obj.value(QStringLiteral("loose")).toDouble();
    if (!std::isfinite(c.value) || !std::isfinite(c.tight) || !std::isfinite(c.loose) || c.loose < c.tight)
        return false;
    c.game = obj.value(QStringLiteral("game")).toString();
    c.section = obj.value(QStringLiteral("section")).toString();
    c.topic = obj.value(QStringLiteral("topic")).toString();
    c.source = obj.value(QStringLiteral("source")).toString();
    c.answer = obj.value(QStringLiteral("answer")).toString();
    if (c.kind == qp::DrillKind::Choice && c.answer.isEmpty())
        c.answer = c.choices.at(c.correct);
    c.percent = obj.value(QStringLiteral("percent")).toBool();
    c.explanation = obj.value(QStringLiteral("explanation")).toString();
    c.book = obj.value(QStringLiteral("book")).toObject().toVariantMap();
    c.given = obj.value(QStringLiteral("given")).toString();

    qp::LeitnerState& s = c.state;
    s.created = dayNumberOr(obj.value(QStringLiteral("created")).toString(), today);
    s.due = dayNumberOr(obj.value(QStringLiteral("due")).toString(), today);
    s.lastSeen = dayNumberOr(obj.value(QStringLiteral("lastSeen")).toString(), s.created);
    s.box = std::clamp(obj.value(QStringLiteral("box")).toInt(1), 1, qp::kLeitnerRetired);
    s.lapses = std::max(0, obj.value(QStringLiteral("lapses")).toInt());
    s.reviews = std::max(0, obj.value(QStringLiteral("reviews")).toInt());
    *card = c;
    return true;
}

QJsonObject MistakeDeck::toJson(const Card& c)
{
    QJsonObject obj;
    obj[QStringLiteral("id")] = c.id;
    obj[QStringLiteral("game")] = c.game;
    obj[QStringLiteral("section")] = c.section;
    obj[QStringLiteral("topic")] = c.topic;
    obj[QStringLiteral("source")] = c.source;
    obj[QStringLiteral("prompt")] = c.prompt;
    obj[QStringLiteral("kind")] = kindName(c.kind);
    obj[QStringLiteral("choices")] = QJsonArray::fromStringList(c.choices);
    obj[QStringLiteral("correct")] = c.correct;
    obj[QStringLiteral("answer")] = c.answer;
    obj[QStringLiteral("value")] = c.value;
    obj[QStringLiteral("tight")] = c.tight;
    obj[QStringLiteral("loose")] = c.loose;
    obj[QStringLiteral("percent")] = c.percent;
    obj[QStringLiteral("explanation")] = c.explanation;
    if (!c.book.isEmpty())
        obj[QStringLiteral("book")] = QJsonObject::fromVariantMap(c.book);
    obj[QStringLiteral("given")] = c.given;
    obj[QStringLiteral("created")] = iso(c.state.created);
    obj[QStringLiteral("due")] = iso(c.state.due);
    obj[QStringLiteral("lastSeen")] = iso(c.state.lastSeen);
    obj[QStringLiteral("box")] = c.state.box;
    obj[QStringLiteral("lapses")] = c.state.lapses;
    obj[QStringLiteral("reviews")] = c.state.reviews;
    return obj;
}

void MistakeDeck::load()
{
    cards_.clear();
    const QString path = filePath();
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return; // no deck yet: it is created with the first mistake
    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &err);
    file.close();
    const QJsonObject root = doc.object();
    if (err.error != QJsonParseError::NoError || !doc.isObject() || root.value(QStringLiteral("format")).toString() != kFormat) {
        // Keep the damaged file for inspection and start afresh.
        const QString aside = QFileInfo(path).absolutePath() + QStringLiteral("/review.corrupt.json");
        QFile::remove(aside);
        QFile::rename(path, aside);
        qWarning("The mistake deck could not be read; it was moved to review.corrupt.json and a new one started.");
        return;
    }
    // A newer version keeps the fields this one knows.
    const int today = localDayNumber();
    std::set<QString> seen;
    for (const QJsonValue& v : root.value(QStringLiteral("cards")).toArray()) {
        Card card;
        if (!v.isObject() || !fromJson(v.toObject(), today, &card) || seen.count(card.id) > 0)
            continue;
        seen.insert(card.id);
        cards_.push_back(card);
    }
}

void MistakeDeck::save() const
{
    QSaveFile file(filePath());
    if (!file.open(QIODevice::WriteOnly))
        return;
    QJsonArray cards;
    for (const Card& c : cards_)
        cards.append(toJson(c));
    QJsonObject root;
    root[QStringLiteral("format")] = kFormat;
    root[QStringLiteral("version")] = kVersion;
    root[QStringLiteral("cards")] = cards;
    file.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
    file.commit();
}

void MistakeDeck::touch()
{
    save();
    ++revision_;
    emit changed();
}

void MistakeDeck::reload()
{
    const bool collect = QSettings().value(kCollectKey, true).toBool();
    if (collect != collecting_) {
        collecting_ = collect;
        emit collectingChanged();
    }
    load();
    ++revision_;
    emit changed();
}

int MistakeDeck::indexOf(const QString& id) const
{
    for (std::size_t i = 0; i < cards_.size(); ++i)
        if (cards_[i].id == id)
            return static_cast<int>(i);
    return -1;
}

std::vector<qp::LeitnerState> MistakeDeck::states() const
{
    std::vector<qp::LeitnerState> list;
    for (const Card& c : cards_)
        list.push_back(c.state);
    return list;
}

void MistakeDeck::add(const qp::DrillItem& item, const QString& given, const QString& source)
{
    if (!collecting_)
        return;
    const int today = localDayNumber();
    const QString id = QString::fromStdString(qp::drillKey(item));
    const int existing = indexOf(id);
    if (existing >= 0) {
        Card& card = cards_[static_cast<std::size_t>(existing)];
        qp::leitnerRelapse(card.state, today);
        card.given = given;
    } else {
        Card c;
        c.id = id;
        c.game = QString::fromStdString(item.game);
        c.section = QString::fromStdString(item.section);
        c.topic = QString::fromStdString(item.topic);
        c.source = source;
        c.prompt = QString::fromStdString(item.prompt);
        c.kind = item.kind;
        c.choices = DrillRunner::toList(item.choices);
        c.correct = item.correct;
        c.answer = QString::fromStdString(item.answer);
        c.value = item.value;
        c.tight = item.tight;
        c.loose = item.loose;
        c.percent = item.percent;
        c.explanation = QString::fromStdString(item.explanation);
        if (item.hasBook)
            c.book = bookSnapshot(item.book, item.tape, item.events);
        c.given = given;
        c.state = qp::leitnerNew(today);
        cards_.push_back(c);
    }
    std::vector<std::size_t> evict = qp::leitnerEvict(states(), kMaxCards);
    std::sort(evict.rbegin(), evict.rend());
    for (std::size_t i : evict)
        cards_.erase(cards_.begin() + static_cast<std::ptrdiff_t>(i));
    touch();
}

RunnerItem MistakeDeck::toRunnerItem(const Card& c) const
{
    RunnerItem it;
    qp::DrillItem& d = it.drill;
    d.game = c.game.toStdString();
    d.section = c.section.toStdString();
    d.topic = c.topic.toStdString();
    d.prompt = c.prompt.toStdString();
    d.kind = c.kind;
    for (const QString& s : c.choices)
        d.choices.push_back(s.toStdString());
    d.correct = c.correct;
    d.answer = c.answer.toStdString();
    d.value = c.value;
    d.tight = c.tight;
    d.loose = c.loose;
    d.percent = c.percent;
    d.explanation = c.explanation.toStdString();
    it.book = c.book;
    it.cardId = c.id;
    return it;
}

std::vector<RunnerItem> MistakeDeck::session(bool early, int limit) const
{
    const int today = localDayNumber();
    std::vector<std::size_t> picked;
    if (!early) {
        picked = qp::leitnerQueue(states(), today, limit);
    } else {
        // Practice ahead: the active cards not due yet, soonest first.
        for (std::size_t i = 0; i < cards_.size(); ++i)
            if (cards_[i].state.box <= qp::kLeitnerBoxes && !qp::leitnerDue(cards_[i].state, today))
                picked.push_back(i);
        std::stable_sort(picked.begin(), picked.end(), [this](std::size_t a, std::size_t b) {
            const qp::LeitnerState& x = cards_[a].state;
            const qp::LeitnerState& y = cards_[b].state;
            return x.due != y.due ? x.due < y.due : x.created < y.created;
        });
        if (picked.size() > static_cast<std::size_t>(std::max(0, limit)))
            picked.resize(static_cast<std::size_t>(std::max(0, limit)));
    }
    std::vector<RunnerItem> items;
    for (std::size_t i : picked)
        items.push_back(toRunnerItem(cards_[i]));
    return items;
}

int MistakeDeck::review(const QString& id, qp::ReviewOutcome outcome)
{
    const int i = indexOf(id);
    if (i < 0)
        return 0;
    Card& card = cards_[static_cast<std::size_t>(i)];
    qp::leitnerReview(card.state, outcome, localDayNumber());
    touch();
    return card.state.box;
}

int MistakeDeck::dueCount(const QString& today) const
{
    const int day = dayNumberOr(today, localDayNumber());
    int n = 0;
    for (const Card& c : cards_)
        n += qp::leitnerDue(c.state, day) ? 1 : 0;
    return n;
}

QVariantMap MistakeDeck::summary(const QString& today) const
{
    const int day = dayNumberOr(today, localDayNumber());
    int due = 0, active = 0, retired = 0;
    int boxes[3] = {0, 0, 0};
    int nextDue = 0;
    bool hasNext = false;
    std::vector<std::pair<QString, int>> games;
    for (const Card& c : cards_) {
        if (c.state.box > qp::kLeitnerBoxes) {
            ++retired;
            continue;
        }
        ++active;
        ++boxes[c.state.box - 1];
        if (qp::leitnerDue(c.state, day)) {
            ++due;
        } else if (!hasNext || c.state.due < nextDue) {
            nextDue = c.state.due;
            hasNext = true;
        }
        const QString name = c.section.isEmpty() ? c.game : c.section;
        auto it = std::find_if(games.begin(), games.end(), [&name](const auto& g) { return g.first == name; });
        if (it == games.end())
            games.emplace_back(name, 1);
        else
            ++it->second;
    }
    std::stable_sort(games.begin(), games.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
    QVariantList gameList;
    for (const auto& g : games)
        gameList << QVariantMap{{QStringLiteral("name"), g.first}, {QStringLiteral("count"), g.second}};
    return {
        {QStringLiteral("due"), due},
        {QStringLiteral("active"), active},
        {QStringLiteral("retired"), retired},
        {QStringLiteral("total"), static_cast<int>(cards_.size())},
        {QStringLiteral("boxes"), QVariantList{boxes[0], boxes[1], boxes[2]}},
        {QStringLiteral("games"), gameList},
        {QStringLiteral("nextDue"), hasNext ? iso(nextDue) : QString()},
    };
}

void MistakeDeck::remove(const QString& id)
{
    const int i = indexOf(id);
    if (i < 0)
        return;
    cards_.erase(cards_.begin() + i);
    touch();
}

void MistakeDeck::clear()
{
    cards_.clear();
    touch();
}
