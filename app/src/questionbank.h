#pragma once

#include <QAbstractListModel>
#include <QHash>
#include <QSet>
#include <QJsonObject>
#include <QStringList>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>
#include <QVector>
#include <QtQml/qqmlregistration.h>

struct QuestionItem {
    QString id;
    QString category;
    QString difficulty;
    QString source;
    QString question;
    QString answer;
    QStringList accept; // alternative accepted answers
    double value = 0.0; // numeric value for answers without an exact form
    bool hasValue = false;
    QString hint;
    QString solution;
    QStringList tags;
    bool userAdded = false;
};

struct StoredHighlight {
    int start = 0;
    int end = 0;
    int color = 0;
    QString text; // the highlighted characters, used to re-anchor if the question text changes
};

// What the user has done with a question: status, star, notes and highlights.
struct QuestionRecord {
    QString status; // "", "solved" or "review"
    bool starred = false;
    QString note;
    QHash<QString, QVector<StoredHighlight>> highlights; // keyed by field: "question" or "solution"
    QStringList photos; // file names in the photos folder, oldest first

    int highlightCount() const;
    bool isEmpty() const
    {
        return status.isEmpty() && !starred && note.isEmpty() && highlightCount() == 0 && photos.isEmpty();
    }
};

// Interview question bank. Questions come from the bundled data/questions.json
// (compiled into the app) plus questions the user adds or imports on-device.
class QuestionBank : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int totalCount READ totalCount NOTIFY countChanged)
    Q_PROPERTY(int revision READ revision NOTIFY progressChanged)
    Q_PROPERTY(int solvedCount READ solvedCount NOTIFY progressChanged)
    Q_PROPERTY(int reviewCount READ reviewCount NOTIFY progressChanged)
    Q_PROPERTY(int starredCount READ starredCount NOTIFY progressChanged)
    Q_PROPERTY(int annotatedCount READ annotatedCount NOTIFY progressChanged)
    Q_PROPERTY(QStringList categories READ categories NOTIFY countChanged)
    // Bundled questions the user has deleted; restoreDeleted() brings them back.
    Q_PROPERTY(int deletedCount READ deletedCount NOTIFY countChanged)
    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY filterChanged)
    Q_PROPERTY(QString categoryFilter READ categoryFilter WRITE setCategoryFilter NOTIFY filterChanged)
    Q_PROPERTY(QString difficultyFilter READ difficultyFilter WRITE setDifficultyFilter NOTIFY filterChanged)
    Q_PROPERTY(QString statusFilter READ statusFilter WRITE setStatusFilter NOTIFY filterChanged)
    // True when the app was built with Qt Multimedia, so photos can be taken in the app.
    Q_PROPERTY(bool cameraSupported READ cameraSupported CONSTANT)

public:
    enum Role {
        IdRole = Qt::UserRole + 1,
        CategoryRole,
        DifficultyRole,
        SourceRole,
        QuestionRole,
        AnswerRole,
        SolutionRole,
        HintRole,
        TagsRole,
        UserAddedRole,
        StatusRole,
        StarredRole,
        HighlightCountRole,
        HasNoteRole,
        PhotoCountRole,
    };
    Q_ENUM(Role)

    explicit QuestionBank(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return static_cast<int>(visible_.size()); }
    int totalCount() const { return static_cast<int>(items_.size()); }
    int deletedCount() const { return static_cast<int>(deleted_.size()); }
    int revision() const { return revision_; }
    int solvedCount() const;
    int reviewCount() const;
    int starredCount() const;
    int annotatedCount() const;
    QStringList categories() const;
    // { total, solved } for one category.
    Q_INVOKABLE QVariantMap categoryProgress(const QString& category) const;

    QString searchText() const { return searchText_; }
    void setSearchText(const QString& text);
    QString categoryFilter() const { return categoryFilter_; }
    void setCategoryFilter(const QString& category);
    QString difficultyFilter() const { return difficultyFilter_; }
    void setDifficultyFilter(const QString& difficulty);
    QString statusFilter() const { return statusFilter_; }
    void setStatusFilter(const QString& status);
    Q_INVOKABLE void clearFilters();

    Q_INVOKABLE QVariantMap get(const QString& id) const;
    Q_INVOKABLE QString randomId(const QString& excludeId = QString()) const;
    Q_INVOKABLE QString nextId(const QString& currentId) const;

    // Returns an empty string on success, otherwise a validation message.
    Q_INVOKABLE QString addQuestion(const QVariantMap& fields);
    // The id of the question the last successful addQuestion() created.
    Q_INVOKABLE QString lastAddedId() const { return lastAddedId_; }
    Q_INVOKABLE QString updateQuestion(const QString& id, const QVariantMap& fields);
    // Deletes any question, with its notes and highlights.
    Q_INVOKABLE bool removeQuestion(const QString& id);
    Q_INVOKABLE void restoreDeleted();
    Q_INVOKABLE QString importJson(const QString& json);
    Q_INVOKABLE QString exportJson(bool userOnly = true) const;
    Q_INVOKABLE void copyToClipboard(const QString& text) const;
    Q_INVOKABLE QString clipboardText() const;

    Q_INVOKABLE QString status(const QString& id) const { return records_.value(id).status; }
    Q_INVOKABLE void setStatus(const QString& id, const QString& status);
    Q_INVOKABLE void setStarred(const QString& id, bool starred);
    Q_INVOKABLE QString note(const QString& id) const { return records_.value(id).note; }
    Q_INVOKABLE void setNote(const QString& id, const QString& note);
    // Clears solved / review marks. Stars, notes and highlights are kept.
    Q_INVOKABLE void resetProgress();

    // Highlights are character ranges [start, end) of the question or solution text as returned by get().
    // field is "question" or "solution"; a negative colour erases.
    Q_INVOKABLE QVariantList highlights(const QString& id, const QString& field) const;
    Q_INVOKABLE void highlight(const QString& id, const QString& field, int start, int end, int color);
    Q_INVOKABLE void clearHighlights(const QString& id);

    // Photos of working or answers, kept in the app's own folder. photos() returns file URLs.
    Q_INVOKABLE QList<QUrl> photos(const QString& id) const;
    // Copies an image (a file or content URL from the picker, or a camera capture) into the photos
    // folder, upright and at most 2048 px on its longer side. Returns an error message, or "".
    Q_INVOKABLE QString addPhoto(const QString& id, const QUrl& source);
    Q_INVOKABLE void removePhoto(const QString& id, const QUrl& photo);
    // For a question that is not saved yet: copies the image into a pending folder in the app's data
    // (picker URLs can stop working later) and returns { url, error }. Pass the url to addPhoto() once the
    // question exists, which moves the file into the photos folder, or to discardStagedPhoto(). Anything
    // left pending is deleted the next time the app starts, and backups leave the pending folder out.
    Q_INVOKABLE QVariantMap stagePhoto(const QUrl& source);
    Q_INVOKABLE void discardStagedPhoto(const QUrl& photo);
    // A file path the camera can save a new capture to.
    Q_INVOKABLE QString newCapturePath() const;
    bool cameraSupported() const;

    // Returns "correct", "close" or "wrong" (or "" when the question has no answer).
    Q_INVOKABLE QString checkAnswer(const QString& id, const QString& attempt) const;

    Q_INVOKABLE void reload();
    Q_INVOKABLE QString storagePath() const;

    // Trims lines, collapses runs of spaces and keeps at most one blank line between paragraphs,
    // so highlight offsets line up with what the text view shows.
    static QString normalizeBody(const QString& text);

signals:
    void countChanged();
    void filterChanged();
    void progressChanged();

private:
    static QVector<QuestionItem> parseQuestions(const QByteArray& json, bool userAdded, QString* error);
    static QJsonObject toJson(const QuestionItem& item);
    static QString makeId(const QuestionItem& item);
    static QuestionItem fromFields(const QVariantMap& fields);
    static QString fieldText(const QuestionItem& item, const QString& field);

    int indexOf(const QString& id) const;
    bool matches(const QuestionItem& item) const;
    void rebuild();
    void saveUserQuestions() const;
    void loadProgress();
    void saveProgress() const;
    void reanchorHighlights();
    void recordChanged(const QString& id, const QVector<int>& roles);
    QString dataDir() const;
    QString photosDir() const;
    QString pendingDir() const;
    void removeCapture(const QUrl& source) const;

    QVector<QuestionItem> items_;
    QVector<int> visible_;
    QHash<QString, QuestionRecord> records_;
    QSet<QString> deleted_;
    QString searchText_;
    QString categoryFilter_;
    QString difficultyFilter_;
    QString statusFilter_;
    int revision_ = 0;
    QString lastAddedId_;
};
