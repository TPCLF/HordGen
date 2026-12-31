#include "translator.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QRegularExpression>

Translator::Translator(QObject *parent)
    : QTranslator(parent)
{
    m_debounce.setSingleShot(true);
    m_debounce.setInterval(80);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, &m_debounce,
            qOverload<>(&QTimer::start));
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, &m_debounce,
            qOverload<>(&QTimer::start));
    connect(&m_debounce, &QTimer::timeout, this, &Translator::reload);
    reload();
}

QString Translator::translate(const char *, const char *sourceText, const char *, int) const
{
    return m_strings.value(QString::fromUtf8(sourceText));
}

void Translator::reload()
{
    const QString path = QDir::homePath() + QStringLiteral("/.config/omarchy/language");
    const QStringList paths = m_watcher.files() + m_watcher.directories();
    if (!paths.isEmpty())
        m_watcher.removePaths(paths);
    const QString directory = QFileInfo(path).absolutePath();
    if (QFileInfo::exists(directory))
        m_watcher.addPath(directory);
    if (QFileInfo::exists(path))
        m_watcher.addPath(path);

    QFile languageFile(path);
    QString language = QLocale::system().name().replace(QLatin1Char('_'), QLatin1Char('-'));
    if (language.isEmpty() || language == QStringLiteral("C"))
        language = QStringLiteral("en");
    if (languageFile.open(QIODevice::ReadOnly)) {
        const QString code = QString::fromUtf8(languageFile.readLine()).trimmed();
        static const QRegularExpression valid(QStringLiteral("^[a-z]{2,3}(-[A-Za-z]{2})?$"));
        if (valid.match(code).hasMatch())
            language = code;
    }
    if (language == m_language)
        return;

    QHash<QString, QString> strings;
    QStringList codes{QStringLiteral("en"), language.section(QLatin1Char('-'), 0, 0), language};
    codes.removeDuplicates();
    for (const QString &code : codes) {
        QFile catalog(QStringLiteral(":/i18n/") + code + QStringLiteral(".json"));
        if (!catalog.open(QIODevice::ReadOnly))
            continue;
        const QJsonObject object = QJsonDocument::fromJson(catalog.readAll()).object();
        for (auto it = object.begin(); it != object.end(); ++it) {
            if (it.value().isString() && !it.value().toString().isEmpty())
                strings.insert(it.key(), it.value().toString());
        }
    }

    m_language = language;
    m_strings = strings;
    const QLocale locale(language);
    QLocale::setDefault(locale);
    QGuiApplication::setLayoutDirection(locale.textDirection());
    emit changed();
}
