#pragma once

#include <QObject>
#include <QJsonArray>
#include <QJsonObject>
#include <QRandomGenerator>
#include <QUrl>
#include <QVariantList>

class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool catalogReady READ catalogReady CONSTANT)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(bool statusError READ statusError NOTIFY changed)
    Q_PROPERTY(QVariantList hoards READ hoards NOTIFY changed)

public:
    explicit Backend(quint32 seed = 0, QObject *parent = nullptr);

    bool catalogReady() const { return m_catalogReady; }
    QString status() const { return m_status; }
    bool statusError() const { return m_statusError; }
    QVariantList hoards() const { return m_hoards; }

    Q_INVOKABLE bool generate(const QString &input);
    Q_INVOKABLE bool exportHoard(const QUrl &fileUrl);

    static bool parseCr(const QString &text, double *cr, QString *error = nullptr);
    static double magicItemChance(double cr);
    static int typicalItemCount(double cr);
    static QString rarityForCr(double cr);

signals:
    void changed();

private:
    struct Group {
        int count = 1;
        double cr = 0;
        int tier = 0;
    };

    bool parseGroups(const QString &input, QList<Group> *groups, QString *error) const;
    QVariantMap rollCreatureItems(const Group &group, const QJsonArray &items);
    QVariantList rollCoins(int tier);
    QVariantMap rollGems(int tier);
    int rollDie(int sides);
    int rollDice(int count, int sides);
    bool rollChance(double chance);
    int tierForCr(double cr) const;
    static QString crLabel(double cr);
    static QString describeJson(const QJsonValue &value);
    static QVariantMap itemDrop(const QJsonObject &item, const QString &rarity);
    QString formatHoardText() const;

    QJsonObject m_catalog;
    bool m_catalogReady = false;
    bool m_statusError = false;
    QString m_status;
    QVariantList m_hoards;
    QRandomGenerator m_random;
};
