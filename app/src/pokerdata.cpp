#include "pokerdata.h"

#include "bots/profiles.hpp"
#include "coach/coach.hpp"
#include "core/cards.hpp"
#include "core/ranges.hpp"
#include "learn/course.hpp"
#include "train/drills.hpp"

#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QQmlEngine>
#include <QStandardPaths>

#include <algorithm>

namespace pokerqt {

QVariant fromJson(const hl::Json& json)
{
    return QJsonDocument::fromJson(QByteArray::fromStdString("[" + json.dump() + "]")).array().first().toVariant();
}

QString str(const std::string& s)
{
    return QString::fromStdString(s);
}

QStringList cards(const std::vector<int>& cs)
{
    QStringList out;
    for (int c : cs)
        if (c >= 0 && c < 52)
            out << str(hl::cardStr(c));
    return out;
}

} // namespace pokerqt

using pokerqt::str;

PokerData* PokerData::instance()
{
    static PokerData* data = new PokerData;
    return data;
}

PokerData* PokerData::create(QQmlEngine*, QJSEngine*)
{
    PokerData* data = instance();
    QQmlEngine::setObjectOwnership(data, QQmlEngine::CppOwnership);
    return data;
}

PokerData::PokerData(QObject* parent)
    : QObject(parent)
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/poker");
    QDir().mkpath(dir);
    hl::setDataDir(dir.toStdString());
    settingsData = hl::Settings::load();
    progress.load();
    history.load();
    hl::statsFromJson(stats, hl::loadJson("stats"));
}

void PokerData::reload()
{
    settingsData = hl::Settings::load();
    progress.load();
    history.load();
    stats = hl::StatsBook();
    hl::statsFromJson(stats, hl::loadJson("stats"));
    emit settingsChanged();
    notifyChanged();
}

void PokerData::notifyChanged()
{
    ++revision_;
    emit changed();
}

QVariantMap PokerData::settings() const
{
    return pokerqt::fromJson(settingsData.toJson()).toMap();
}

void PokerData::setSetting(const QString& key, const QVariant& value)
{
    hl::Json j = settingsData.toJson();
    const QByteArray encoded = QJsonDocument(QJsonArray{QJsonValue::fromVariant(value)}).toJson(QJsonDocument::Compact);
    const hl::Json parsed = hl::Json::parse(encoded.toStdString());
    if (!parsed.isArray() || parsed.size() != 1)
        return;
    j[key.toStdString()] = parsed.arr().front();
    settingsData = hl::Settings::fromJson(j);
    settingsData.save();
    emit settingsChanged();
}

QVariantList PokerData::lineups() const
{
    QVariantList out;
    for (const hl::Lineup& l : hl::lineups()) {
        QStringList seats;
        for (const auto& s : l.seats)
            seats << str(hl::profile(s).label);
        out << QVariantMap{{"key", str(l.key)}, {"label", str(l.label)}, {"seats", seats}};
    }
    return out;
}

QVariantList PokerData::profiles() const
{
    QVariantList out;
    for (const std::string& key : hl::profileKeys()) {
        const hl::Profile& p = hl::profile(key);
        out << QVariantMap{{"key", str(p.key)}, {"label", str(p.label)}, {"style", str(p.style)},
                           {"desc", str(p.desc)}, {"tip", str(p.tip)}};
    }
    return out;
}

QVariantMap PokerData::summary() const
{
    const hl::Totals t = progress.totals();
    QVariantList grades;
    for (int i = 0; i < 5; ++i)
        grades << QVariantMap{{"label", str(hl::gradeLabel(static_cast<hl::GradeLevel>(i)))}, {"count", t.grades[i]}};

    QVariantList leaks;
    std::vector<std::pair<std::string, int>> tags(progress.tags.begin(), progress.tags.end());
    std::sort(tags.begin(), tags.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
    for (const auto& [key, count] : tags) {
        const hl::LeakTag* tag = hl::leakTag(key);
        leaks << QVariantMap{{"label", str(tag ? tag->label : key)}, {"tip", str(tag ? tag->tip : "")}, {"count", count}};
    }

    QVariantList positions;
    for (const char* pos : {"UTG", "UTG+1", "UTG+2", "LJ", "HJ", "CO", "BTN", "SB", "BB"}) {
        auto it = progress.byPosition.find(pos);
        if (it == progress.byPosition.end() || it->second.hands == 0)
            continue;
        positions << QVariantMap{{"position", QString::fromLatin1(pos)}, {"hands", it->second.hands},
                                 {"vpip", double(it->second.vpip) / it->second.hands}, {"netBB", it->second.netBB}};
    }

    QVariantList drills;
    for (int k = 0; k < static_cast<int>(hl::DrillKind::Count); ++k) {
        const hl::DrillInfo& info = hl::drillInfo(static_cast<hl::DrillKind>(k));
        auto it = progress.drills.find(info.key);
        const hl::DrillStat d = it == progress.drills.end() ? hl::DrillStat{} : it->second;
        drills << QVariantMap{{"key", str(info.key)}, {"title", str(info.title)}, {"attempts", d.attempts},
                              {"correct", d.correct}, {"bestStreak", d.bestStreak},
                              {"avgScore", d.attempts ? double(d.scoreSum) / d.attempts : 0.0}};
    }

    QVariantList cumulative;
    double run = 0;
    const int start = std::max(0, static_cast<int>(progress.hands.size()) - 300);
    for (int i = start; i < static_cast<int>(progress.hands.size()); ++i) {
        run += progress.hands[i].netBB;
        cumulative << run;
    }

    return {
        {"hands", t.hands},
        {"decisions", t.decisions},
        {"netBB", t.netBB},
        {"bb100", t.bb100},
        {"accuracy", t.accuracy},
        {"evLossBB", progress.evLossBB},
        {"sessions", progress.sessions},
        {"grades", grades},
        {"leaks", leaks},
        {"positions", positions},
        {"drills", drills},
        {"cumulative", cumulative},
    };
}

QVariantList PokerData::recentHands(int limit) const
{
    QVariantList out;
    const int n = static_cast<int>(history.hands.size());
    for (int i = n - 1; i >= 0 && static_cast<int>(out.size()) < limit; --i) {
        const hl::HandRecord& r = history.hands[i];
        QStringList hole;
        for (const auto& p : r.players)
            if (p.seat == r.heroSeat)
                hole = pokerqt::cards({p.hole[0], p.hole[1]});
        bool any = false;
        const hl::GradeLevel worst = r.worstGrade(any);
        out << QVariantMap{
            {"index", i},
            {"handNo", r.handNo},
            {"netBB", double(r.heroNet()) / std::max(1, r.bb)},
            {"hole", hole},
            {"board", pokerqt::cards(r.board)},
            {"grade", any ? static_cast<int>(worst) : -1},
            {"gradeLabel", any ? str(hl::gradeLabel(worst)) : QString()},
            {"decisions", static_cast<int>(r.decisions.size())},
        };
    }
    return out;
}

QVariantMap PokerData::handRecord(int index) const
{
    if (index < 0 || index >= static_cast<int>(history.hands.size()))
        return {};
    const hl::HandRecord& r = history.hands[index];
    QVariantList players;
    for (const auto& p : r.players) {
        auto net = r.nets.find(p.seat);
        auto shown = r.showdownNames.find(p.seat);
        const bool hero = p.seat == r.heroSeat;
        players << QVariantMap{
            {"seat", p.seat},
            {"name", str(p.name)},
            {"position", str(p.position)},
            {"hero", hero},
            {"profile", p.profile.empty() ? QString() : str(hl::profile(p.profile).label)},
            {"hole", hero || shown != r.showdownNames.end() || settingsData.revealInReview
                         ? QVariant(pokerqt::cards({p.hole[0], p.hole[1]})) : QVariant(QStringList())},
            {"handName", shown == r.showdownNames.end() ? QString() : str(shown->second)},
            {"netBB", net == r.nets.end() ? 0.0 : double(net->second) / std::max(1, r.bb)},
        };
    }
    QVariantList steps;
    for (std::size_t i = 0; i < r.steps.size(); ++i) {
        const hl::Snapshot& s = r.steps[i];
        QVariantMap decision;
        for (const auto& d : r.decisions) {
            if (d.step != static_cast<int>(i))
                continue;
            QStringList lines;
            for (const auto& l : d.lines)
                lines << str(l);
            decision = {{"grade", static_cast<int>(d.grade)}, {"gradeLabel", str(hl::gradeLabel(d.grade))},
                        {"heroLabel", str(d.heroLabel)}, {"bestLabel", str(d.bestLabel)},
                        {"evLossBB", d.hasEvLoss ? d.evLossBB : 0.0}, {"lines", lines}};
        }
        steps << QVariantMap{{"label", str(s.label)}, {"street", str(hl::streetName(s.street))},
                             {"board", pokerqt::cards(s.board)}, {"pot", s.potTotal()}, {"hero", s.seat == r.heroSeat},
                             {"decision", decision}};
    }
    return {{"handNo", r.handNo}, {"blinds", QStringLiteral("%1/%2").arg(r.sb).arg(r.bb)},
            {"netBB", double(r.heroNet()) / std::max(1, r.bb)}, {"board", pokerqt::cards(r.board)},
            {"players", players}, {"steps", steps}};
}

QVariantList PokerData::course() const
{
    static const char* const types[] = {"heading", "para", "bullets", "cards", "tip", "example", "rows", "rankings", "drill"};
    QVariantList out;
    for (const auto& ch : hl::ui::course()) {
        QVariantList blocks;
        for (const auto& b : ch.blocks)
            blocks << QVariantMap{{"type", QString::fromLatin1(types[b.type])}, {"a", str(b.a)}, {"b", str(b.b)}};
        out << QVariantMap{{"key", str(ch.key)}, {"title", str(ch.title)}, {"summary", str(ch.summary)},
                           {"read", progress.learnRead.count(ch.key) > 0}, {"blocks", blocks}};
    }
    return out;
}

QVariantList PokerData::drills() const
{
    QVariantList out;
    for (int k = 0; k < static_cast<int>(hl::DrillKind::Count); ++k) {
        const hl::DrillInfo& info = hl::drillInfo(static_cast<hl::DrillKind>(k));
        out << QVariantMap{{"key", str(info.key)}, {"title", str(info.title)}, {"desc", str(info.desc)}};
    }
    return out;
}

QVariantMap PokerData::rangeChart(const QString& position) const
{
    QStringList positions;
    for (const auto& p : hl::rfiPositions())
        positions << str(p);
    const std::string key = position.isEmpty() && !positions.isEmpty() ? positions.front().toStdString() : position.toStdString();
    const hl::ClassSet* set = hl::rfiSet(key);
    QVariantList cells;
    for (const hl::HandClass& c : hl::R().classes) {
        const char* type = c.type == hl::ClassType::Pair ? "pair" : c.type == hl::ClassType::Suited ? "suited" : "offsuit";
        cells << QVariantMap{{"name", str(c.name)}, {"row", c.row}, {"col", c.col}, {"type", QString::fromLatin1(type)},
                             {"open", set ? bool(set->test(c.index)) : false}};
    }
    std::sort(cells.begin(), cells.end(), [](const QVariant& a, const QVariant& b) {
        const QVariantMap x = a.toMap(), y = b.toMap();
        return x["row"].toInt() * 13 + x["col"].toInt() < y["row"].toInt() * 13 + y["col"].toInt();
    });
    return {{"positions", positions}, {"position", str(key)}, {"cells", cells},
            {"width", hl::rfiWidth(key)}, {"text", str(hl::rfiChartText(key))}};
}

void PokerData::markChapterRead(const QString& key)
{
    if (progress.learnRead.insert(key.toStdString()).second) {
        progress.save();
        notifyChanged();
    }
}

void PokerData::resetProgress()
{
    progress.reset();
    progress.save();
    history.clear();
    history.save();
    stats.resetAll();
    hl::saveJson("stats", hl::statsToJson(stats));
    notifyChanged();
}
