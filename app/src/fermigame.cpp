#include "fermigame.h"

#include <QSettings>

FermiMarkets::FermiMarkets(QObject* parent)
    : QObject(parent)
{
    shotClock_ = QSettings().value(QStringLiteral("fermi/shotClock"), true).toBool();
}

void FermiMarkets::setShotClock(bool on)
{
    if (on == shotClock_)
        return;
    shotClock_ = on;
    QSettings().setValue(QStringLiteral("fermi/shotClock"), on);
    emit shotClockChanged();
}

QString FermiMarkets::prompt() const
{
    return running() ? QString::fromStdString(game_.current().prompt) : QString();
}

QString FermiMarkets::unit() const
{
    return running() ? QString::fromStdString(game_.current().unit) : QString();
}

QString FermiMarkets::category() const
{
    return running() ? QString::fromStdString(game_.current().category) : QString();
}

QVariantMap FermiMarkets::toMap(const qp::FermiRound& r)
{
    const qp::FermiQuestion& q = r.question;
    const QString unit = QString::fromStdString(q.unit);
    QString side;
    if (r.score.quoted)
        side = r.score.hit ? QStringLiteral("inside") : q.truth > r.ask ? QStringLiteral("above") : QStringLiteral("below");
    QVariantMap m;
    m[QStringLiteral("prompt")] = QString::fromStdString(q.prompt);
    m[QStringLiteral("unit")] = unit;
    m[QStringLiteral("category")] = QString::fromStdString(q.category);
    m[QStringLiteral("bid")] = r.bid;
    m[QStringLiteral("ask")] = r.ask;
    m[QStringLiteral("bidText")] = r.score.quoted ? QString::fromStdString(qp::formatQuantity(r.bid)) : QString();
    m[QStringLiteral("askText")] = r.score.quoted ? QString::fromStdString(qp::formatQuantity(r.ask)) : QString();
    m[QStringLiteral("truth")] = q.truth;
    m[QStringLiteral("truthText")] = QString::fromStdString(qp::formatFull(q.truth))
                                          + (unit.isEmpty() || unit.startsWith(QLatin1Char('%')) ? unit : QStringLiteral(" ") + unit);
    m[QStringLiteral("quoted")] = r.score.quoted;
    m[QStringLiteral("hit")] = r.score.hit;
    m[QStringLiteral("points")] = r.score.points;
    m[QStringLiteral("explanation")] = QString::fromStdString(q.explanation);
    m[QStringLiteral("side")] = side;
    return m;
}

QVariantMap FermiMarkets::lastRound() const
{
    return game_.history().empty() ? QVariantMap() : toMap(game_.history().back());
}

QVariantList FermiMarkets::history() const
{
    QVariantList list;
    for (const qp::FermiRound& r : game_.history())
        list << toMap(r);
    return list;
}

void FermiMarkets::start()
{
    game_.start(rng_);
    emit stateChanged();
}

bool FermiMarkets::quote(double bid, double ask)
{
    if (!running() || !game_.quote(bid, ask))
        return false;
    afterRound();
    return true;
}

void FermiMarkets::timeout()
{
    if (!running())
        return;
    game_.timeout();
    afterRound();
}

void FermiMarkets::afterRound()
{
    emit stateChanged();
    emit revealed();
    if (game_.finished())
        emit gameOver();
}

void FermiMarkets::reset()
{
    game_ = qp::FermiGame();
    emit stateChanged();
}

QVariant FermiMarkets::parse(const QString& text) const
{
    const auto v = qp::parseQuantity(text.toStdString());
    return v ? QVariant(*v) : QVariant();
}

QString FermiMarkets::formatFull(double value) const
{
    return QString::fromStdString(qp::formatFull(value));
}

QString FermiMarkets::formatShort(double value) const
{
    return QString::fromStdString(qp::formatQuantity(value));
}
