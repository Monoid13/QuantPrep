#include <QFont>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QUrl>

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);
    // The app is shown as "Toilet Trading", but these names locate its settings and data folder: they must
    // stay "QuantPrep" so existing installs keep their scores, questions and photos.
    QGuiApplication::setOrganizationName(QStringLiteral("QuantPrep"));
    QGuiApplication::setApplicationName(QStringLiteral("QuantPrep"));
    QGuiApplication::setApplicationVersion(QStringLiteral(QUANTPREP_VERSION));
    QGuiApplication::setWindowIcon(QIcon(QStringLiteral(":/qt/qml/QuantPrep/icons/icon.png")));

    // Bundle the font so symbols (card suits, ⌫, ★, ✎ ...) render on every phone. Android's default
    // fonts lack many of them and would show empty boxes.
    for (const char* file : {"DejaVuSans.ttf", "DejaVuSans-Bold.ttf"})
        QFontDatabase::addApplicationFont(QStringLiteral(":/qt/qml/QuantPrep/fonts/") + QLatin1String(file));
    const QString family = QStringLiteral("DejaVu Sans");
    QGuiApplication::setFont(QFont(family));
    for (const char* other : {"Roboto", "sans-serif", "Noto Sans"})
        QFont::insertSubstitution(QLatin1String(other), family);

    QQuickStyle::setStyle(QStringLiteral("Material"));

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/qt/qml"));
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(1); },
        Qt::QueuedConnection);
    engine.load(QUrl(QStringLiteral("qrc:/qt/qml/QuantPrep/Main.qml")));

    return app.exec();
}
