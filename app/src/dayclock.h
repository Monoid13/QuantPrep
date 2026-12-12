#pragma once

#include "quantcore/calendar.hpp"

#include <QDate>
#include <QString>
#include <QtGlobal>

// The user's local calendar date. Daily workouts, streaks and review due dates all follow it, so a day
// starts at local midnight. For testing, QUANTPREP_TODAY=YYYY-MM-DD in the environment overrides it.
inline QString localToday()
{
    const QString overridden = qEnvironmentVariable("QUANTPREP_TODAY");
    if (!overridden.isEmpty() && qp::parseIsoDate(overridden.toStdString()))
        return overridden;
    return QDate::currentDate().toString(Qt::ISODate);
}

// Today as a day number (see quantcore/calendar.hpp).
inline int localDayNumber()
{
    const auto day = qp::parseIsoDate(localToday().toStdString());
    return day ? *day : 0;
}

// A day number from an ISO date, or `fallback` for an empty or invalid one.
inline int dayNumberOr(const QString& iso, int fallback)
{
    const auto day = qp::parseIsoDate(iso.toStdString());
    return day ? *day : fallback;
}
