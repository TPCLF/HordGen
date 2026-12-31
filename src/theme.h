#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QTimer>

class QProcess;

class Theme : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString accent READ accent NOTIFY changed)
    Q_PROPERTY(int radius READ radius NOTIFY changed)

public:
    explicit Theme(QObject *parent = nullptr);
    ~Theme() override;

    QString accent() const { return m_accent; }
    int radius() const { return m_radius; }

signals:
    void changed();

private:
    void reload();
    void refreshRounding();

    QString m_directory;
    QString m_accent = QStringLiteral("#FFD60A");
    int m_radius = 0;
    QString m_hyprctl;
    QFileSystemWatcher m_watcher;
    QTimer m_debounce;
    QTimer m_roundingPoll;
    QTimer m_roundingTimeout;
    QProcess *m_roundingProcess = nullptr;
};
