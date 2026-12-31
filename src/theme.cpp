#include "theme.h"

#include <QColor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>

#include <cmath>

Theme::Theme(QObject *parent)
    : QObject(parent),
      m_directory(QDir::homePath() + QStringLiteral("/.local/state/omarchy/current")),
      m_roundingProcess(new QProcess(this))
{
    m_debounce.setSingleShot(true);
    m_debounce.setInterval(80);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, &m_debounce,
            qOverload<>(&QTimer::start));
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, &m_debounce,
            qOverload<>(&QTimer::start));
    connect(&m_debounce, &QTimer::timeout, this, &Theme::reload);

    if (!qEnvironmentVariableIsEmpty("HYPRLAND_INSTANCE_SIGNATURE"))
        m_hyprctl = QStandardPaths::findExecutable(QStringLiteral("hyprctl"));
    m_roundingPoll.setInterval(1000);
    m_roundingTimeout.setSingleShot(true);
    m_roundingTimeout.setInterval(500);
    connect(&m_roundingPoll, &QTimer::timeout, this, &Theme::refreshRounding);
    connect(&m_roundingTimeout, &QTimer::timeout, m_roundingProcess, &QProcess::kill);
    connect(m_roundingProcess, &QProcess::finished, this, [this](int exitCode) {
        m_roundingTimeout.stop();
        const QJsonObject result =
            QJsonDocument::fromJson(m_roundingProcess->readAllStandardOutput()).object();
        const int radius = result.value(QStringLiteral("int")).toInt(-1);
        if (exitCode == 0 && radius >= 0 && radius != m_radius) {
            m_radius = radius;
            emit changed();
        }
    });
    connect(m_roundingProcess, &QProcess::errorOccurred, &m_roundingTimeout, &QTimer::stop);
    if (!m_hyprctl.isEmpty())
        m_roundingPoll.start();
    reload();
}

Theme::~Theme()
{
    if (m_roundingProcess->state() != QProcess::NotRunning) {
        m_roundingProcess->kill();
        m_roundingProcess->waitForFinished(1000);
    }
}

void Theme::refreshRounding()
{
    if (m_hyprctl.isEmpty() || m_roundingProcess->state() != QProcess::NotRunning)
        return;
    m_roundingProcess->start(m_hyprctl, {QStringLiteral("-j"), QStringLiteral("getoption"),
                                         QStringLiteral("decoration:rounding")});
    m_roundingTimeout.start();
}

void Theme::reload()
{
    const QStringList paths = m_watcher.files() + m_watcher.directories();
    if (!paths.isEmpty())
        m_watcher.removePaths(paths);

    QString ancestor = m_directory;
    while (!QFileInfo::exists(ancestor) && ancestor != QStringLiteral("/"))
        ancestor = QFileInfo(ancestor).absolutePath();
    const QStringList candidates{
        ancestor,
        QFileInfo(ancestor).absolutePath(),
        m_directory,
        m_directory + QStringLiteral("/theme"),
        m_directory + QStringLiteral("/theme/colors.toml"),
    };
    for (const QString &path : candidates) {
        if (QFileInfo::exists(path))
            m_watcher.addPath(path);
    }

    QFile colors(m_directory + QStringLiteral("/theme/colors.toml"));
    QString accent = QStringLiteral("#FFD60A");
    if (colors.open(QIODevice::ReadOnly)) {
        static const QRegularExpression expression(
            QStringLiteral(R"re(^\s*accent\s*=\s*["'](#[0-9a-fA-F]{6})["'])re"),
            QRegularExpression::MultilineOption);
        const auto match = expression.match(QString::fromUtf8(colors.readAll()));
        if (match.hasMatch() && QColor(match.captured(1)).isValid())
            accent = match.captured(1);
    }
    if (accent != m_accent) {
        m_accent = accent;
        emit changed();
    }
    refreshRounding();
}
