#include "backup.h"

#include "appsettings.h"
#include "mistakedeck.h"
#include "pokerdata.h"
#include "questionbank.h"
#include "statsstore.h"

#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlEngine>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>

namespace {
const QString kFormat = QStringLiteral("quantprep-backup");
constexpr int kVersion = 1;
// Kept out of backups: the safety copy itself.
const QString kSafetyDir = QStringLiteral("backups");
// Also kept out: images picked for a question that has not been saved yet (see QuestionBank::stagePhoto).
const QString kPendingDir = QStringLiteral("pending-photos");

// A path from a backup is only accepted if it stays inside the data folder.
bool safeRelativePath(const QString& path)
{
    if (path.isEmpty() || QDir::isAbsolutePath(path) || path.contains(QLatin1Char('\\')))
        return false;
    for (const QString& part : path.split(QLatin1Char('/')))
        if (part.isEmpty() || part == QLatin1String(".") || part == QLatin1String(".."))
            return false;
    return !path.startsWith(kSafetyDir + QLatin1Char('/')) && !path.startsWith(kPendingDir + QLatin1Char('/'));
}

QString openablePath(const QUrl& url)
{
    // Android pickers return content:// URLs, which QFile opens as strings.
    return url.isLocalFile() ? url.toLocalFile() : url.toString();
}
} // namespace

Backup::Backup(QObject* parent)
    : QObject(parent)
{
}

bool Backup::saveDialogSupported() const
{
#ifdef Q_OS_IOS
    return false;
#else
    return true;
#endif
}

QString Backup::dataDir() const
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir;
}

QString Backup::safetyCopyPath() const
{
    return dataDir() + QLatin1Char('/') + kSafetyDir + QStringLiteral("/before-last-import.json");
}

bool Backup::canUndoImport() const
{
    return QFileInfo::exists(safetyCopyPath());
}

QString Backup::suggestedFileName() const
{
    return QStringLiteral("ToiletTrading-backup-%1.json").arg(QDate::currentDate().toString(Qt::ISODate));
}

QByteArray Backup::build() const
{
    const QDir root(dataDir());
    QJsonObject files;
    QDirIterator it(root.absolutePath(), QDir::Files | QDir::Hidden | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        const QString rel = root.relativeFilePath(path);
        if (!safeRelativePath(rel))
            continue;
        QFile f(path);
        if (f.open(QIODevice::ReadOnly))
            files[rel] = QString::fromLatin1(f.readAll().toBase64());
    }

    QJsonObject settings;
    QSettings s;
    for (const QString& key : s.allKeys())
        settings[key] = QJsonValue::fromVariant(s.value(key));

    QJsonObject out;
    out[QStringLiteral("format")] = kFormat;
    out[QStringLiteral("version")] = kVersion;
    out[QStringLiteral("app")] = QStringLiteral(QUANTPREP_VERSION);
    out[QStringLiteral("created")] = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    out[QStringLiteral("files")] = files;
    out[QStringLiteral("settings")] = settings;
    return QJsonDocument(out).toJson(QJsonDocument::Compact);
}

bool Backup::parse(const QByteArray& bytes, QJsonObject* root, QString* error)
{
    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(bytes, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        *error = QStringLiteral("That file is not a Toilet Trading backup (it is not valid JSON).");
        return false;
    }
    *root = doc.object();
    if (root->value(QStringLiteral("format")).toString() != kFormat) {
        *error = QStringLiteral("That file is not a Toilet Trading backup.");
        return false;
    }
    if (root->value(QStringLiteral("version")).toInt() > kVersion) {
        *error = QStringLiteral("This backup was made by a newer version of Toilet Trading. Update the app first.");
        return false;
    }
    if (!root->value(QStringLiteral("files")).isObject()) {
        *error = QStringLiteral("The backup is damaged: it has no data.");
        return false;
    }
    return true;
}

QString Backup::summarize(const QJsonObject& root)
{
    const QJsonObject files = root.value(QStringLiteral("files")).toObject();
    int photos = 0;
    for (auto it = files.begin(); it != files.end(); ++it)
        photos += it.key().startsWith(QLatin1String("photos/")) ? 1 : 0;

    auto json = [&](const QString& name) {
        return QJsonDocument::fromJson(QByteArray::fromBase64(files.value(name).toString().toLatin1()));
    };
    const int questions = json(QStringLiteral("questions.json")).object().value(QStringLiteral("questions")).toArray().size()
                          + json(QStringLiteral("questions.json")).array().size();
    const int annotated = json(QStringLiteral("progress.json")).object().value(QStringLiteral("questions")).toObject().size();
    int scores = 0;
    const QJsonObject games = json(QStringLiteral("stats.json")).object().value(QStringLiteral("games")).toObject();
    for (auto it = games.begin(); it != games.end(); ++it)
        scores += it.value().toArray().size();
    const int reviewCards = json(QStringLiteral("review.json")).object().value(QStringLiteral("cards")).toArray().size();
    const bool poker = files.contains(QStringLiteral("poker/progress.json")) || files.contains(QStringLiteral("poker/history.json"));

    QStringList parts;
    parts << QStringLiteral("%1 added question%2").arg(questions).arg(questions == 1 ? "" : "s");
    parts << QStringLiteral("%1 with notes or marks").arg(annotated);
    parts << QStringLiteral("%1 photo%2").arg(photos).arg(photos == 1 ? "" : "s");
    parts << QStringLiteral("%1 game score%2").arg(scores).arg(scores == 1 ? "" : "s");
    parts << QStringLiteral("%1 review card%2").arg(reviewCards).arg(reviewCards == 1 ? "" : "s");
    if (poker)
        parts << QStringLiteral("poker history");
    return parts.join(QStringLiteral(", "));
}

QVariantMap Backup::writeTo(const QString& path, bool isLocal)
{
    const QByteArray bytes = build();
    bool ok = false;
    if (isLocal) {
        QSaveFile f(path);
        ok = f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size() && f.commit();
    } else {
        QFile f(path);
        ok = f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(bytes) == bytes.size();
        f.close();
    }
    QJsonObject root;
    QString error;
    parse(bytes, &root, &error);
    return {
        {QStringLiteral("ok"), ok},
        {QStringLiteral("error"), ok ? QString() : QStringLiteral("Could not write the backup file.")},
        {QStringLiteral("path"), path},
        {QStringLiteral("summary"), summarize(root)},
    };
}

QVariantMap Backup::exportTo(const QUrl& target)
{
    return writeTo(openablePath(target), target.isLocalFile());
}

QVariantMap Backup::exportToDocuments()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    QDir().mkpath(dir);
    QString path = dir + QLatin1Char('/') + suggestedFileName();
    for (int n = 2; QFileInfo::exists(path); ++n)
        path = dir + QLatin1Char('/') + suggestedFileName().replace(QStringLiteral(".json"), QStringLiteral("-%1.json").arg(n));
    return writeTo(path, true);
}

QVariantMap Backup::inspect(const QUrl& source) const
{
    QFile f(openablePath(source));
    if (!f.open(QIODevice::ReadOnly))
        return {{QStringLiteral("ok"), false}, {QStringLiteral("error"), QStringLiteral("Could not open that file.")}};
    QJsonObject root;
    QString error;
    if (!parse(f.readAll(), &root, &error))
        return {{QStringLiteral("ok"), false}, {QStringLiteral("error"), error}};
    const QDateTime created = QDateTime::fromString(root.value(QStringLiteral("created")).toString(), Qt::ISODate);
    return {
        {QStringLiteral("ok"), true},
        {QStringLiteral("created"), created.isValid() ? created.toLocalTime().toString(QStringLiteral("d MMM yyyy, HH:mm")) : QString()},
        {QStringLiteral("app"), root.value(QStringLiteral("app")).toString()},
        {QStringLiteral("summary"), summarize(root)},
    };
}

QVariantMap Backup::restore(const QByteArray& bytes, bool keepSafetyCopy)
{
    QJsonObject root;
    QString error;
    if (!parse(bytes, &root, &error))
        return {{QStringLiteral("ok"), false}, {QStringLiteral("error"), error}};

    // Decode and check everything before touching the current data.
    const QJsonObject files = root.value(QStringLiteral("files")).toObject();
    QHash<QString, QByteArray> decoded;
    for (auto it = files.begin(); it != files.end(); ++it) {
        if (!safeRelativePath(it.key()) || !it.value().isString())
            return {{QStringLiteral("ok"), false}, {QStringLiteral("error"), QStringLiteral("The backup is damaged: it has an invalid file entry.")}};
        decoded.insert(it.key(), QByteArray::fromBase64(it.value().toString().toLatin1()));
    }

    const QString dir = dataDir();
    if (keepSafetyCopy) {
        QDir().mkpath(dir + QLatin1Char('/') + kSafetyDir);
        QSaveFile safety(safetyCopyPath());
        const QByteArray current = build();
        if (!safety.open(QIODevice::WriteOnly) || safety.write(current) != current.size() || !safety.commit())
            return {{QStringLiteral("ok"), false}, {QStringLiteral("error"), QStringLiteral("Could not keep a safety copy of the current data, so nothing was changed.")}};
    }

    // Replace the data folder's contents, keeping the safety copy.
    const QDir folder(dir);
    for (const QFileInfo& entry : folder.entryInfoList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot)) {
        if (entry.fileName() == kSafetyDir)
            continue;
        if (entry.isDir())
            QDir(entry.absoluteFilePath()).removeRecursively();
        else
            QFile::remove(entry.absoluteFilePath());
    }
    for (auto it = decoded.begin(); it != decoded.end(); ++it) {
        const QString path = dir + QLatin1Char('/') + it.key();
        QDir().mkpath(QFileInfo(path).absolutePath());
        QSaveFile f(path);
        if (!f.open(QIODevice::WriteOnly) || f.write(it.value()) != it.value().size() || !f.commit())
            return {{QStringLiteral("ok"), false}, {QStringLiteral("error"), QStringLiteral("Could not write %1. Use Undo import to go back.").arg(it.key())}};
    }

    QSettings s;
    s.clear();
    const QJsonObject settings = root.value(QStringLiteral("settings")).toObject();
    for (auto it = settings.begin(); it != settings.end(); ++it)
        s.setValue(it.key(), it.value().toVariant());
    s.sync();

    reloadEverything();
    emit changed();
    emit restored();
    return {{QStringLiteral("ok"), true}, {QStringLiteral("summary"), summarize(root)}};
}

QVariantMap Backup::importFrom(const QUrl& source)
{
    QFile f(openablePath(source));
    if (!f.open(QIODevice::ReadOnly))
        return {{QStringLiteral("ok"), false}, {QStringLiteral("error"), QStringLiteral("Could not open that file.")}};
    return restore(f.readAll(), true);
}

QVariantMap Backup::undoImport()
{
    QFile f(safetyCopyPath());
    if (!f.open(QIODevice::ReadOnly))
        return {{QStringLiteral("ok"), false}, {QStringLiteral("error"), QStringLiteral("There is no import to undo.")}};
    const QByteArray bytes = f.readAll();
    f.close();
    QVariantMap result = restore(bytes, false);
    if (result.value(QStringLiteral("ok")).toBool()) {
        QFile::remove(safetyCopyPath());
        emit changed();
    }
    return result;
}

void Backup::reloadEverything()
{
    // The singletons QML uses, created on first use; reload whichever exist.
    if (QQmlEngine* engine = qmlEngine(this)) {
        if (auto* stats = engine->singletonInstance<StatsStore*>(QStringLiteral("QuantPrep"), QStringLiteral("StatsStore")))
            stats->reload();
        if (auto* bank = engine->singletonInstance<QuestionBank*>(QStringLiteral("QuantPrep"), QStringLiteral("QuestionBank")))
            bank->reload();
    }
    PokerData::instance()->reload();
    MistakeDeck::instance()->reload();
    AppSettings::instance()->reload();
}
