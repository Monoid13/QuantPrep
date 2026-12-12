#pragma once

#include <QObject>
#include <QString>
#include <QUrl>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class QJsonObject;

// Backs up and restores everything the app keeps on the device: questions, notes, highlights,
// marks, photos, game scores and daily workouts, the mistake deck, poker history and settings, as a
// single JSON file.
//
// Format: { "format": "quantprep-backup", "version": 1, "app": "1.7.0", "created": ISO time,
//           "files": { "relative/path": base64, ... }, "settings": { key: value, ... } }
// File paths are relative to the app data folder.
class Backup : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // iOS has no "save as" dialog: there the backup goes to the app's Documents folder, which the
    // Files app shows under On My iPhone > Toilet Trading.
    Q_PROPERTY(bool saveDialogSupported READ saveDialogSupported CONSTANT)
    // True when a safety copy from before the last import can be restored.
    Q_PROPERTY(bool canUndoImport READ canUndoImport NOTIFY changed)

public:
    explicit Backup(QObject* parent = nullptr);

    bool saveDialogSupported() const;
    bool canUndoImport() const;

    // A file name such as "ToiletTrading-backup-2026-12-11.json".
    Q_INVOKABLE QString suggestedFileName() const;
    // Writes a backup to `target` (a file or content URL). Returns { ok, error, path, summary }.
    Q_INVOKABLE QVariantMap exportTo(const QUrl& target);
    // Writes a backup to the Documents folder. Returns the same as exportTo.
    Q_INVOKABLE QVariantMap exportToDocuments();
    // Reads a backup without changing anything. Returns { ok, error, created, app, summary }.
    Q_INVOKABLE QVariantMap inspect(const QUrl& source) const;
    // Replaces all current data with the backup's, after keeping a safety copy of the current data.
    // Returns { ok, error, summary }.
    Q_INVOKABLE QVariantMap importFrom(const QUrl& source);
    // Puts back the data from just before the last import.
    Q_INVOKABLE QVariantMap undoImport();

signals:
    void changed();
    // Emitted after an import so screens can reload what they show.
    void restored();

private:
    QString dataDir() const;
    QString safetyCopyPath() const;
    QByteArray build() const;
    QVariantMap writeTo(const QString& path, bool isLocal);
    QVariantMap restore(const QByteArray& bytes, bool keepSafetyCopy);
    static bool parse(const QByteArray& bytes, QJsonObject* root, QString* error);
    static QString summarize(const QJsonObject& root);
    void reloadEverything();
};
