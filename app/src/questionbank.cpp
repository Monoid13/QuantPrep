#include "questionbank.h"

#include "quantcore/answer_check.hpp"
#include "quantcore/highlights.hpp"

#include <QClipboard>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QDateTime>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImage>
#include <QImageReader>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRandomGenerator>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>

#include <algorithm>
#include <vector>

namespace {
const QString kBundledPath = QStringLiteral(":/qt/qml/QuantPrep/data/questions.json");
const QString kQuestionField = QStringLiteral("question");
const QString kSolutionField = QStringLiteral("solution");

QString field(const QJsonObject& o, const char* key)
{
    return o.value(QLatin1String(key)).toString().trimmed();
}

QStringList splitAccept(const QString& text)
{
    QStringList out;
    for (const QString& part : text.split(';', Qt::SkipEmptyParts))
        if (!part.trimmed().isEmpty())
            out << part.trimmed();
    return out;
}

// A file name in dir that is not taken yet: stem.suffix, or stem-2.suffix, stem-3.suffix, ...
// (two photos added in the same millisecond must not share a file).
QString freeFileName(const QString& dir, const QString& stem, const QString& suffix)
{
    QString name = stem + QLatin1Char('.') + suffix;
    for (int n = 2; QFileInfo::exists(dir + QLatin1Char('/') + name); ++n)
        name = stem + QStringLiteral("-%1.").arg(n) + suffix;
    return name;
}

// Copies an image (a file or content URL from the picker, or a camera capture) into dir, upright and at
// most 2048 px on its longer side. Returns the new file's name, or an empty string with *error set.
QString storeImage(const QUrl& source, const QString& dir, const QString& stem, QString* error)
{
    // Pickers on Android hand back content:// URLs, which QFile and QImageReader can open as strings.
    const QString path = source.isLocalFile() ? source.toLocalFile() : source.toString();
    QImageReader reader(path);
    reader.setAutoTransform(true); // apply the camera's EXIF rotation once, so the stored image is upright
    QImage image = reader.read();
    if (!image.isNull()) {
        constexpr int kMaxSide = 2048;
        if (std::max(image.width(), image.height()) > kMaxSide)
            image = image.scaled(kMaxSide, kMaxSide, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        const QString name = freeFileName(dir, stem, QStringLiteral("jpg"));
        if (!image.save(dir + QLatin1Char('/') + name, "JPG", 88)) {
            *error = QStringLiteral("Could not save the photo.");
            return {};
        }
        return name;
    }
    // Not an image Qt can decode (HEIC on some phones): keep the original file as it is.
    const QString suffix = QFileInfo(source.fileName()).suffix().toLower();
    const QString name = freeFileName(dir, stem, suffix.isEmpty() ? QStringLiteral("jpg") : suffix);
    if (!QFile::copy(path, dir + QLatin1Char('/') + name)) {
        *error = QStringLiteral("Could not read that image.");
        return {};
    }
    return name;
}

// True when url is a file directly inside dir.
bool isFileIn(const QUrl& url, const QString& dir)
{
    return url.isLocalFile() && QFileInfo(url.toLocalFile()).absolutePath() == QFileInfo(dir).absoluteFilePath();
}

std::vector<qp::HighlightSpan> toSpans(const QVector<StoredHighlight>& stored)
{
    std::vector<qp::HighlightSpan> spans;
    spans.reserve(static_cast<std::size_t>(stored.size()));
    for (const StoredHighlight& h : stored)
        spans.push_back({h.start, h.end, h.color});
    return spans;
}

QVector<StoredHighlight> fromSpans(const std::vector<qp::HighlightSpan>& spans, const QString& text)
{
    QVector<StoredHighlight> out;
    for (const qp::HighlightSpan& s : spans)
        out.push_back({s.start, s.end, s.color, text.mid(s.start, s.end - s.start)});
    return out;
}
} // namespace

int QuestionRecord::highlightCount() const
{
    int n = 0;
    for (const auto& list : highlights)
        n += static_cast<int>(list.size());
    return n;
}

QuestionBank::QuestionBank(QObject* parent)
    : QAbstractListModel(parent)
{
    // Images picked for a question that was never saved (the app closed on the Add question page).
    QDir(dataDir() + QStringLiteral("/pending-photos")).removeRecursively();
    reload();
}

QString QuestionBank::dataDir() const
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir;
}

QString QuestionBank::photosDir() const
{
    const QString dir = dataDir() + QStringLiteral("/photos");
    QDir().mkpath(dir);
    return dir;
}

QString QuestionBank::pendingDir() const
{
    const QString dir = dataDir() + QStringLiteral("/pending-photos");
    QDir().mkpath(dir);
    return dir;
}

bool QuestionBank::cameraSupported() const
{
#ifdef QUANTPREP_HAS_CAMERA
    return true;
#else
    return false;
#endif
}

QList<QUrl> QuestionBank::photos(const QString& id) const
{
    QList<QUrl> list;
    const QString dir = photosDir();
    for (const QString& name : records_.value(id).photos)
        list << QUrl::fromLocalFile(dir + QLatin1Char('/') + name);
    return list;
}

QString QuestionBank::newCapturePath() const
{
    return photosDir() + QStringLiteral("/capture-%1.jpg").arg(QDateTime::currentMSecsSinceEpoch());
}

QString QuestionBank::addPhoto(const QString& id, const QUrl& source)
{
    if (indexOf(id) < 0)
        return QStringLiteral("Question not found.");
    const QString dir = photosDir();
    const QString stem = QStringLiteral("q-%1-%2")
                             .arg(QString::fromLatin1(QCryptographicHash::hash(id.toUtf8(), QCryptographicHash::Sha1).toHex().left(10)))
                             .arg(QDateTime::currentMSecsSinceEpoch());
    QString name;
    if (isFileIn(source, pendingDir())) {
        // Already copied in by stagePhoto(): move it across as it is.
        const QFileInfo staged(source.toLocalFile());
        name = freeFileName(dir, stem, staged.suffix().isEmpty() ? QStringLiteral("jpg") : staged.suffix());
        if (!QFile::rename(staged.absoluteFilePath(), dir + QLatin1Char('/') + name))
            return QStringLiteral("Could not save the photo.");
    } else {
        QString error;
        name = storeImage(source, dir, stem, &error);
        if (name.isEmpty())
            return error;
        removeCapture(source);
    }

    records_[id].photos << name;
    recordChanged(id, {PhotoCountRole});
    return {};
}

QVariantMap QuestionBank::stagePhoto(const QUrl& source)
{
    const QString dir = pendingDir();
    QString error;
    const QString name = storeImage(source, dir, QStringLiteral("pending-%1").arg(QDateTime::currentMSecsSinceEpoch()), &error);
    if (name.isEmpty())
        return {{QStringLiteral("error"), error}};
    removeCapture(source);
    return {{QStringLiteral("url"), QUrl::fromLocalFile(dir + QLatin1Char('/') + name)}, {QStringLiteral("error"), QString()}};
}

void QuestionBank::discardStagedPhoto(const QUrl& photo)
{
    if (isFileIn(photo, pendingDir()))
        QFile::remove(photo.toLocalFile());
}

void QuestionBank::removeCapture(const QUrl& source) const
{
    // A camera capture was only a temporary file in the photos folder.
    if (isFileIn(source, photosDir()) && source.fileName().startsWith(QLatin1String("capture-")))
        QFile::remove(source.toLocalFile());
}

void QuestionBank::removePhoto(const QString& id, const QUrl& photo)
{
    const QString name = QFileInfo(photo.toLocalFile()).fileName();
    if (!records_.contains(id) || !records_[id].photos.contains(name))
        return;
    records_[id].photos.removeAll(name);
    QFile::remove(photosDir() + QLatin1Char('/') + name);
    recordChanged(id, {PhotoCountRole});
}

QString QuestionBank::storagePath() const
{
    return dataDir() + QStringLiteral("/questions.json");
}

QString QuestionBank::normalizeBody(const QString& text)
{
    QString s = text;
    s.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    s.replace(QLatin1Char('\r'), QLatin1Char('\n'));
    QStringList out;
    bool pendingBlank = false;
    for (const QString& line : s.split(QLatin1Char('\n'))) {
        const QString t = line.simplified();
        if (t.isEmpty()) {
            pendingBlank = !out.isEmpty();
            continue;
        }
        if (pendingBlank)
            out << QString();
        pendingBlank = false;
        out << t;
    }
    return out.join(QLatin1Char('\n'));
}

void QuestionBank::reload()
{
    beginResetModel();
    items_.clear();
    loadProgress();

    QFile bundled(kBundledPath);
    QSet<QString> bundledIds;
    if (bundled.open(QIODevice::ReadOnly))
        for (const QuestionItem& q : parseQuestions(bundled.readAll(), false, nullptr)) {
            bundledIds.insert(q.id);
            if (!deleted_.contains(q.id))
                items_.push_back(q);
        }
    // Forget deletions of built-in questions that no longer ship with the app.
    deleted_.intersect(bundledIds);

    QFile user(storagePath());
    if (user.open(QIODevice::ReadOnly)) {
        QSet<QString> seen;
        for (const QuestionItem& q : items_)
            seen.insert(q.id);
        for (const QuestionItem& q : parseQuestions(user.readAll(), true, nullptr))
            if (!seen.contains(q.id))
                items_.push_back(q);
    }

    reanchorHighlights();
    visible_.clear();
    for (int i = 0; i < items_.size(); ++i)
        if (matches(items_[i]))
            visible_.push_back(i);
    endResetModel();
    ++revision_;
    emit countChanged();
    emit progressChanged();
}

QVector<QuestionItem> QuestionBank::parseQuestions(const QByteArray& json, bool userAdded, QString* error)
{
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        if (error)
            *error = QStringLiteral("Invalid JSON: %1 (offset %2)").arg(parseError.errorString()).arg(parseError.offset);
        return {};
    }

    QJsonArray array;
    if (doc.isArray())
        array = doc.array();
    else if (doc.isObject() && doc.object().value(QStringLiteral("questions")).isArray())
        array = doc.object().value(QStringLiteral("questions")).toArray();
    else if (doc.isObject())
        array.append(doc.object());

    QVector<QuestionItem> out;
    for (const QJsonValue& v : array) {
        const QJsonObject o = v.toObject();
        QuestionItem q;
        q.question = normalizeBody(o.value(QStringLiteral("question")).toString());
        if (q.question.isEmpty())
            continue;
        q.id = field(o, "id");
        q.category = field(o, "category");
        q.difficulty = field(o, "difficulty");
        q.source = field(o, "source");
        if (q.source.isEmpty())
            q.source = field(o, "firm");
        q.answer = o.value(QStringLiteral("answer")).isDouble()
            ? QString::number(o.value(QStringLiteral("answer")).toDouble(), 'g', 12)
            : field(o, "answer");
        const QJsonValue accept = o.value(QStringLiteral("accept"));
        if (accept.isArray()) {
            for (const QJsonValue& a : accept.toArray())
                if (!a.toVariant().toString().trimmed().isEmpty())
                    q.accept << a.toVariant().toString().trimmed();
        } else if (accept.isString()) {
            q.accept = splitAccept(accept.toString());
        }
        if (o.value(QStringLiteral("value")).isDouble()) {
            q.value = o.value(QStringLiteral("value")).toDouble();
            q.hasValue = true;
        }
        q.hint = normalizeBody(o.value(QStringLiteral("hint")).toString());
        q.solution = normalizeBody(o.value(QStringLiteral("solution")).toString());
        for (const QJsonValue& t : o.value(QStringLiteral("tags")).toArray())
            q.tags << t.toString();
        if (q.category.isEmpty())
            q.category = QStringLiteral("General");
        if (q.id.isEmpty())
            q.id = makeId(q);
        q.userAdded = userAdded;
        out.push_back(q);
    }
    if (error && out.isEmpty())
        *error = QStringLiteral("No questions found. Each question needs at least a \"question\" field.");
    return out;
}

QJsonObject QuestionBank::toJson(const QuestionItem& q)
{
    QJsonObject o;
    o[QStringLiteral("id")] = q.id;
    o[QStringLiteral("category")] = q.category;
    if (!q.difficulty.isEmpty())
        o[QStringLiteral("difficulty")] = q.difficulty;
    if (!q.source.isEmpty())
        o[QStringLiteral("source")] = q.source;
    o[QStringLiteral("question")] = q.question;
    if (!q.answer.isEmpty())
        o[QStringLiteral("answer")] = q.answer;
    if (!q.accept.isEmpty())
        o[QStringLiteral("accept")] = QJsonArray::fromStringList(q.accept);
    if (q.hasValue)
        o[QStringLiteral("value")] = q.value;
    if (!q.hint.isEmpty())
        o[QStringLiteral("hint")] = q.hint;
    if (!q.solution.isEmpty())
        o[QStringLiteral("solution")] = q.solution;
    if (!q.tags.isEmpty())
        o[QStringLiteral("tags")] = QJsonArray::fromStringList(q.tags);
    return o;
}

QString QuestionBank::makeId(const QuestionItem& item)
{
    const QByteArray digest
        = QCryptographicHash::hash(item.question.toUtf8(), QCryptographicHash::Sha1).toHex().left(12);
    return QStringLiteral("q-") + QString::fromLatin1(digest);
}

QuestionItem QuestionBank::fromFields(const QVariantMap& fields)
{
    QuestionItem q;
    q.question = normalizeBody(fields.value(QStringLiteral("question")).toString());
    q.answer = fields.value(QStringLiteral("answer")).toString().trimmed();
    q.accept = splitAccept(fields.value(QStringLiteral("accept")).toString());
    q.hint = normalizeBody(fields.value(QStringLiteral("hint")).toString());
    q.solution = normalizeBody(fields.value(QStringLiteral("solution")).toString());
    q.category = fields.value(QStringLiteral("category")).toString().trimmed();
    q.difficulty = fields.value(QStringLiteral("difficulty")).toString().trimmed();
    q.source = fields.value(QStringLiteral("source")).toString().trimmed();
    for (const QString& tag : fields.value(QStringLiteral("tags")).toString().split(',', Qt::SkipEmptyParts))
        if (!tag.trimmed().isEmpty())
            q.tags << tag.trimmed();
    if (q.category.isEmpty())
        q.category = QStringLiteral("General");
    q.userAdded = true;
    return q;
}

QString QuestionBank::fieldText(const QuestionItem& item, const QString& field)
{
    if (field == kQuestionField)
        return item.question;
    if (field == kSolutionField)
        return item.solution;
    return {};
}

int QuestionBank::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : count();
}

QVariant QuestionBank::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= visible_.size())
        return {};
    const QuestionItem& q = items_[visible_[index.row()]];
    switch (role) {
    case IdRole:
        return q.id;
    case CategoryRole:
        return q.category;
    case DifficultyRole:
        return q.difficulty;
    case SourceRole:
        return q.source;
    case Qt::DisplayRole:
    case QuestionRole:
        return q.question;
    case AnswerRole:
        return q.answer;
    case SolutionRole:
        return q.solution;
    case HintRole:
        return q.hint;
    case TagsRole:
        return q.tags;
    case UserAddedRole:
        return q.userAdded;
    case StatusRole:
        return records_.value(q.id).status;
    case StarredRole:
        return records_.value(q.id).starred;
    case HighlightCountRole:
        return records_.value(q.id).highlightCount();
    case HasNoteRole:
        return !records_.value(q.id).note.trimmed().isEmpty();
    case PhotoCountRole:
        return static_cast<int>(records_.value(q.id).photos.size());
    default:
        return {};
    }
}

QHash<int, QByteArray> QuestionBank::roleNames() const
{
    return {
        {IdRole, "questionId"},
        {CategoryRole, "category"},
        {DifficultyRole, "difficulty"},
        {SourceRole, "source"},
        {QuestionRole, "question"},
        {AnswerRole, "answer"},
        {SolutionRole, "solution"},
        {HintRole, "hint"},
        {TagsRole, "tags"},
        {UserAddedRole, "userAdded"},
        {StatusRole, "status"},
        {StarredRole, "starred"},
        {HighlightCountRole, "highlightCount"},
        {HasNoteRole, "hasNote"},
        {PhotoCountRole, "photoCount"},
    };
}

int QuestionBank::solvedCount() const
{
    int n = 0;
    for (const QuestionItem& q : items_)
        if (records_.value(q.id).status == QLatin1String("solved"))
            ++n;
    return n;
}

int QuestionBank::reviewCount() const
{
    int n = 0;
    for (const QuestionItem& q : items_)
        if (records_.value(q.id).status == QLatin1String("review"))
            ++n;
    return n;
}

int QuestionBank::starredCount() const
{
    int n = 0;
    for (const QuestionItem& q : items_)
        if (records_.value(q.id).starred)
            ++n;
    return n;
}

int QuestionBank::annotatedCount() const
{
    int n = 0;
    for (const QuestionItem& q : items_) {
        const QuestionRecord r = records_.value(q.id);
        if (r.highlightCount() > 0 || !r.note.trimmed().isEmpty())
            ++n;
    }
    return n;
}

QStringList QuestionBank::categories() const
{
    QStringList list;
    for (const QuestionItem& q : items_)
        if (!list.contains(q.category))
            list << q.category;
    list.sort(Qt::CaseInsensitive);
    return list;
}

QVariantMap QuestionBank::categoryProgress(const QString& category) const
{
    int total = 0;
    int solved = 0;
    for (const QuestionItem& q : items_) {
        if (q.category != category)
            continue;
        ++total;
        if (records_.value(q.id).status == QLatin1String("solved"))
            ++solved;
    }
    return {{QStringLiteral("total"), total}, {QStringLiteral("solved"), solved}};
}

void QuestionBank::setSearchText(const QString& text)
{
    if (text == searchText_)
        return;
    searchText_ = text;
    emit filterChanged();
    rebuild();
}

void QuestionBank::setCategoryFilter(const QString& category)
{
    if (category == categoryFilter_)
        return;
    categoryFilter_ = category;
    emit filterChanged();
    rebuild();
}

void QuestionBank::setDifficultyFilter(const QString& difficulty)
{
    if (difficulty == difficultyFilter_)
        return;
    difficultyFilter_ = difficulty;
    emit filterChanged();
    rebuild();
}

void QuestionBank::setStatusFilter(const QString& status)
{
    if (status == statusFilter_)
        return;
    statusFilter_ = status;
    emit filterChanged();
    rebuild();
}

void QuestionBank::clearFilters()
{
    searchText_.clear();
    categoryFilter_.clear();
    difficultyFilter_.clear();
    statusFilter_.clear();
    emit filterChanged();
    rebuild();
}

bool QuestionBank::matches(const QuestionItem& q) const
{
    if (!categoryFilter_.isEmpty() && q.category.compare(categoryFilter_, Qt::CaseInsensitive) != 0)
        return false;
    if (!difficultyFilter_.isEmpty() && q.difficulty.compare(difficultyFilter_, Qt::CaseInsensitive) != 0)
        return false;
    const QuestionRecord record = records_.value(q.id);
    if (!statusFilter_.isEmpty()) {
        bool keep = false;
        if (statusFilter_ == QLatin1String("new"))
            keep = record.status.isEmpty();
        else if (statusFilter_ == QLatin1String("starred"))
            keep = record.starred;
        else if (statusFilter_ == QLatin1String("annotated"))
            keep = record.highlightCount() > 0 || !record.note.trimmed().isEmpty();
        else
            keep = record.status == statusFilter_;
        if (!keep)
            return false;
    }
    if (!searchText_.trimmed().isEmpty()) {
        const QString needle = searchText_.trimmed();
        const bool hit = q.question.contains(needle, Qt::CaseInsensitive)
            || q.category.contains(needle, Qt::CaseInsensitive) || q.source.contains(needle, Qt::CaseInsensitive)
            || q.tags.join(' ').contains(needle, Qt::CaseInsensitive)
            || record.note.contains(needle, Qt::CaseInsensitive);
        if (!hit)
            return false;
    }
    return true;
}

void QuestionBank::rebuild()
{
    beginResetModel();
    visible_.clear();
    for (int i = 0; i < items_.size(); ++i)
        if (matches(items_[i]))
            visible_.push_back(i);
    endResetModel();
    emit countChanged();
}

int QuestionBank::indexOf(const QString& id) const
{
    for (int i = 0; i < items_.size(); ++i)
        if (items_[i].id == id)
            return i;
    return -1;
}

QVariantMap QuestionBank::get(const QString& id) const
{
    const int i = indexOf(id);
    if (i < 0)
        return {};
    const QuestionItem& q = items_[i];
    const QuestionRecord record = records_.value(q.id);
    return {
        {QStringLiteral("questionId"), q.id},
        {QStringLiteral("category"), q.category},
        {QStringLiteral("difficulty"), q.difficulty},
        {QStringLiteral("source"), q.source},
        {QStringLiteral("question"), q.question},
        {QStringLiteral("answer"), q.answer},
        {QStringLiteral("accept"), q.accept.join(QStringLiteral("; "))},
        {QStringLiteral("hint"), q.hint},
        {QStringLiteral("solution"), q.solution},
        {QStringLiteral("tags"), q.tags.join(QStringLiteral(", "))},
        {QStringLiteral("userAdded"), q.userAdded},
        {QStringLiteral("status"), record.status},
        {QStringLiteral("starred"), record.starred},
        {QStringLiteral("note"), record.note},
        {QStringLiteral("highlightCount"), record.highlightCount()},
    };
}

QString QuestionBank::randomId(const QString& excludeId) const
{
    if (visible_.isEmpty())
        return {};
    if (visible_.size() == 1)
        return items_[visible_.front()].id;
    for (int attempt = 0; attempt < 10; ++attempt) {
        const int pick = visible_[QRandomGenerator::global()->bounded(static_cast<int>(visible_.size()))];
        if (items_[pick].id != excludeId)
            return items_[pick].id;
    }
    return items_[visible_.front()].id;
}

QString QuestionBank::nextId(const QString& currentId) const
{
    if (visible_.isEmpty())
        return {};
    const int current = indexOf(currentId);
    const int pos = static_cast<int>(visible_.indexOf(current));
    return items_[visible_[(pos + 1) % visible_.size()]].id;
}

QString QuestionBank::addQuestion(const QVariantMap& fields)
{
    QuestionItem q = fromFields(fields);
    if (q.question.isEmpty())
        return QStringLiteral("The question text is required.");
    q.id = makeId(q);
    if (indexOf(q.id) >= 0)
        return QStringLiteral("This question is already in the bank.");
    items_.push_back(q);
    lastAddedId_ = q.id;
    saveUserQuestions();
    rebuild();
    return {};
}

QString QuestionBank::updateQuestion(const QString& id, const QVariantMap& fields)
{
    const int i = indexOf(id);
    if (i < 0)
        return QStringLiteral("Question not found.");
    if (!items_[i].userAdded)
        return QStringLiteral("Bundled questions are read-only. Edit data/questions.json instead.");
    QuestionItem q = fromFields(fields);
    if (q.question.isEmpty())
        return QStringLiteral("The question text is required.");
    q.id = id;
    items_[i] = q;
    saveUserQuestions();
    reanchorHighlights();
    saveProgress();
    rebuild();
    ++revision_;
    emit progressChanged();
    return {};
}

bool QuestionBank::removeQuestion(const QString& id)
{
    const int i = indexOf(id);
    if (i < 0)
        return false;
    // Bundled questions can't be removed from the app itself, so remember them as deleted.
    if (!items_[i].userAdded)
        deleted_.insert(id);
    const bool userAdded = items_[i].userAdded;
    items_.removeAt(i);
    for (const QString& name : records_.value(id).photos)
        QFile::remove(photosDir() + QLatin1Char('/') + name);
    records_.remove(id);
    if (userAdded)
        saveUserQuestions();
    saveProgress();
    rebuild();
    ++revision_;
    emit progressChanged();
    return true;
}

void QuestionBank::restoreDeleted()
{
    if (deleted_.isEmpty())
        return;
    deleted_.clear();
    saveProgress();
    reload();
}

QString QuestionBank::importJson(const QString& json)
{
    QString error;
    const QVector<QuestionItem> incoming = parseQuestions(json.toUtf8(), true, &error);
    if (incoming.isEmpty())
        return error;

    int added = 0;
    int duplicates = 0;
    for (const QuestionItem& q : incoming) {
        if (indexOf(q.id) >= 0) {
            ++duplicates;
            continue;
        }
        items_.push_back(q);
        ++added;
    }
    saveUserQuestions();
    rebuild();
    QString message = QStringLiteral("Imported %1 question%2.").arg(added).arg(added == 1 ? "" : "s");
    if (duplicates)
        message += QStringLiteral(" Skipped %1 already in the bank.").arg(duplicates);
    return message;
}

QString QuestionBank::exportJson(bool userOnly) const
{
    QJsonArray array;
    for (const QuestionItem& q : items_)
        if (!userOnly || q.userAdded)
            array.append(toJson(q));
    QJsonObject root;
    root[QStringLiteral("version")] = 1;
    root[QStringLiteral("questions")] = array;
    return QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Indented));
}

void QuestionBank::copyToClipboard(const QString& text) const
{
    if (QClipboard* clipboard = QGuiApplication::clipboard())
        clipboard->setText(text);
}

QString QuestionBank::clipboardText() const
{
    if (QClipboard* clipboard = QGuiApplication::clipboard())
        return clipboard->text();
    return {};
}

void QuestionBank::saveUserQuestions() const
{
    QSaveFile file(storagePath());
    if (!file.open(QIODevice::WriteOnly))
        return;
    file.write(exportJson(true).toUtf8());
    file.commit();
}

void QuestionBank::recordChanged(const QString& id, const QVector<int>& roles)
{
    if (records_.contains(id) && records_.value(id).isEmpty())
        records_.remove(id);
    saveProgress();
    ++revision_;
    const int row = static_cast<int>(visible_.indexOf(indexOf(id)));
    if (row >= 0)
        emit dataChanged(index(row), index(row), QList<int>(roles.begin(), roles.end()));
    emit progressChanged();
}

void QuestionBank::setStatus(const QString& id, const QString& status)
{
    if (records_.value(id).status == status)
        return;
    records_[id].status = status;
    recordChanged(id, {StatusRole});
}

void QuestionBank::setStarred(const QString& id, bool starred)
{
    if (records_.value(id).starred == starred)
        return;
    records_[id].starred = starred;
    recordChanged(id, {StarredRole});
}

void QuestionBank::setNote(const QString& id, const QString& note)
{
    if (records_.value(id).note == note)
        return;
    records_[id].note = note;
    recordChanged(id, {HasNoteRole});
}

void QuestionBank::resetProgress()
{
    for (auto it = records_.begin(); it != records_.end();) {
        it->status.clear();
        if (it->isEmpty())
            it = records_.erase(it);
        else
            ++it;
    }
    saveProgress();
    ++revision_;
    if (!visible_.isEmpty())
        emit dataChanged(index(0), index(static_cast<int>(visible_.size()) - 1), {StatusRole});
    emit progressChanged();
}

QVariantList QuestionBank::highlights(const QString& id, const QString& field) const
{
    QVariantList list;
    for (const StoredHighlight& h : records_.value(id).highlights.value(field))
        list << QVariantMap{
            {QStringLiteral("start"), h.start},
            {QStringLiteral("end"), h.end},
            {QStringLiteral("color"), h.color},
        };
    return list;
}

void QuestionBank::highlight(const QString& id, const QString& field, int start, int end, int color)
{
    const int i = indexOf(id);
    if (i < 0)
        return;
    const QString text = fieldText(items_[i], field);
    if (text.isEmpty())
        return;
    start = std::clamp(start, 0, static_cast<int>(text.size()));
    end = std::clamp(end, 0, static_cast<int>(text.size()));
    if (start == end)
        return;

    QuestionRecord& record = records_[id];
    const auto before = toSpans(record.highlights.value(field));
    const auto after = qp::paintSpan(before, start, end, color);
    if (after == before) {
        if (record.isEmpty())
            records_.remove(id);
        return;
    }
    if (after.empty())
        record.highlights.remove(field);
    else
        record.highlights[field] = fromSpans(after, text);
    recordChanged(id, {HighlightCountRole});
}

void QuestionBank::clearHighlights(const QString& id)
{
    if (records_.value(id).highlightCount() == 0)
        return;
    records_[id].highlights.clear();
    recordChanged(id, {HighlightCountRole});
}

void QuestionBank::reanchorHighlights()
{
    for (auto it = records_.begin(); it != records_.end(); ++it) {
        if (it->highlights.isEmpty())
            continue;
        const int i = indexOf(it.key());
        if (i < 0)
            continue; // keep annotations for questions that may be re-imported later
        for (auto f = it->highlights.begin(); f != it->highlights.end();) {
            const QString text = fieldText(items_[i], f.key());
            std::vector<qp::HighlightSpan> spans;
            for (const StoredHighlight& h : f.value()) {
                const int length = h.end - h.start;
                if (length <= 0)
                    continue;
                if (h.text.isEmpty() || text.mid(h.start, length) == h.text) {
                    spans.push_back({h.start, h.end, h.color});
                    continue;
                }
                const int moved = static_cast<int>(text.indexOf(h.text));
                if (moved >= 0)
                    spans.push_back({moved, moved + static_cast<int>(h.text.size()), h.color});
            }
            spans = qp::normalizeSpans(spans, static_cast<int>(text.size()));
            if (spans.empty()) {
                f = it->highlights.erase(f);
            } else {
                f.value() = fromSpans(spans, text);
                ++f;
            }
        }
    }
}

QString QuestionBank::checkAnswer(const QString& id, const QString& attempt) const
{
    const int i = indexOf(id);
    if (i < 0 || items_[i].answer.isEmpty())
        return {};
    const QuestionItem& q = items_[i];
    qp::AnswerKey key;
    key.accepted.push_back(q.answer.toStdString());
    for (const QString& a : q.accept)
        key.accepted.push_back(a.toStdString());
    if (q.hasValue)
        key.value = q.value;
    switch (qp::checkAnswer(key, attempt.toStdString())) {
    case qp::AnswerVerdict::Correct:
        return QStringLiteral("correct");
    case qp::AnswerVerdict::Close:
        return QStringLiteral("close");
    case qp::AnswerVerdict::Wrong:
        break;
    }
    return QStringLiteral("wrong");
}

void QuestionBank::loadProgress()
{
    records_.clear();
    deleted_.clear();
    QFile file(dataDir() + QStringLiteral("/progress.json"));
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();

    // Version 1 was a flat { id: status } map.
    if (!root.contains(QStringLiteral("version"))) {
        for (auto it = root.begin(); it != root.end(); ++it)
            if (!it.value().toString().isEmpty())
                records_[it.key()].status = it.value().toString();
        return;
    }

    for (const QJsonValue& v : root.value(QStringLiteral("deleted")).toArray())
        deleted_.insert(v.toString());
    const QJsonObject questions = root.value(QStringLiteral("questions")).toObject();
    for (auto it = questions.begin(); it != questions.end(); ++it) {
        const QJsonObject o = it.value().toObject();
        QuestionRecord r;
        r.status = o.value(QStringLiteral("status")).toString();
        r.starred = o.value(QStringLiteral("starred")).toBool();
        r.note = o.value(QStringLiteral("note")).toString();
        const QJsonObject fields = o.value(QStringLiteral("highlights")).toObject();
        for (auto f = fields.begin(); f != fields.end(); ++f) {
            QVector<StoredHighlight> list;
            for (const QJsonValue& v : f.value().toArray()) {
                const QJsonObject h = v.toObject();
                list.push_back({h.value(QStringLiteral("start")).toInt(), h.value(QStringLiteral("end")).toInt(),
                                h.value(QStringLiteral("color")).toInt(), h.value(QStringLiteral("text")).toString()});
            }
            if (!list.isEmpty())
                r.highlights.insert(f.key(), list);
        }
        for (const QJsonValue& v : o.value(QStringLiteral("photos")).toArray())
            r.photos << v.toString();
        if (!r.isEmpty())
            records_.insert(it.key(), r);
    }
}

void QuestionBank::saveProgress() const
{
    QJsonObject questions;
    for (auto it = records_.begin(); it != records_.end(); ++it) {
        const QuestionRecord& r = it.value();
        if (r.isEmpty())
            continue;
        QJsonObject o;
        if (!r.status.isEmpty())
            o[QStringLiteral("status")] = r.status;
        if (r.starred)
            o[QStringLiteral("starred")] = true;
        if (!r.note.isEmpty())
            o[QStringLiteral("note")] = r.note;
        if (!r.photos.isEmpty())
            o[QStringLiteral("photos")] = QJsonArray::fromStringList(r.photos);
        if (r.highlightCount() > 0) {
            QJsonObject fields;
            for (auto f = r.highlights.begin(); f != r.highlights.end(); ++f) {
                QJsonArray list;
                for (const StoredHighlight& h : f.value())
                    list.append(QJsonObject{
                        {QStringLiteral("start"), h.start},
                        {QStringLiteral("end"), h.end},
                        {QStringLiteral("color"), h.color},
                        {QStringLiteral("text"), h.text},
                    });
                fields[f.key()] = list;
            }
            o[QStringLiteral("highlights")] = fields;
        }
        questions[it.key()] = o;
    }
    QJsonObject root;
    root[QStringLiteral("version")] = 2;
    if (!deleted_.isEmpty()) {
        QStringList ids(deleted_.begin(), deleted_.end());
        ids.sort();
        root[QStringLiteral("deleted")] = QJsonArray::fromStringList(ids);
    }
    root[QStringLiteral("questions")] = questions;

    QSaveFile file(dataDir() + QStringLiteral("/progress.json"));
    if (!file.open(QIODevice::WriteOnly))
        return;
    file.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
    file.commit();
}
