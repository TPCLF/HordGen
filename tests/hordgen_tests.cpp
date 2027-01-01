#include <QtTest>

#include "backend.h"

#include <QFile>
#include <QLocale>
#include <QTemporaryDir>

class HordGenTests : public QObject {
    Q_OBJECT

private slots:
    void parsesFractionalChallengeRatings()
    {
        double cr = 0;
        QString error;
        QVERIFY(Backend::parseCr(QStringLiteral("1 / 4"), &cr, &error));
        QCOMPARE(cr, 0.25);
        QVERIFY(!Backend::parseCr(QStringLiteral("1/0"), &cr, &error));
        QVERIFY(error.contains(QStringLiteral("zero")));
    }

    void rejectsInvalidChallengeRatings()
    {
        double cr = 0;
        QString error;
        QVERIFY(!Backend::parseCr(QStringLiteral("dragon"), &cr, &error));
        QVERIFY(!error.isEmpty());
        QVERIFY(!Backend::parseCr(QStringLiteral("31"), &cr, &error));
        QVERIFY(error.contains(QStringLiteral("between 0 and 30")));
    }

    void followsRequestedMagicItemProgression()
    {
        QCOMPARE(Backend::magicItemChance(1), 3.0);
        QCOMPARE(Backend::magicItemChance(20), 99.0);
        QCOMPARE(Backend::typicalItemCount(10), 1);
        QCOMPARE(Backend::typicalItemCount(11), 2);
        QCOMPARE(Backend::typicalItemCount(13), 3);
        QCOMPARE(Backend::typicalItemCount(15), 4);
        QCOMPARE(Backend::typicalItemCount(17), 5);
        QCOMPARE(Backend::rarityForCr(1), QStringLiteral("common"));
        QCOMPARE(Backend::rarityForCr(20), QStringLiteral("legendary"));
    }

    void generatesCoinsGemsAndPerCreatureMagicLoot()
    {
        Backend backend(42);
        QVERIFY(backend.catalogReady());
        QVERIFY(backend.generate(QStringLiteral("2x CR 0, CR 20")));
        QCOMPARE(backend.hoards().size(), 2);

        const QVariantMap low = backend.hoards().at(0).toMap();
        QCOMPARE(low.value(QStringLiteral("coins")).toList().size(), 4);
        QCOMPARE(low.value(QStringLiteral("groups")).toList().size(), 1);
        const QVariantMap noMagic = low.value(QStringLiteral("groups")).toList().first().toMap();
        QCOMPARE(noMagic.value(QStringLiteral("creaturesWithItems")).toInt(), 0);
        QCOMPARE(noMagic.value(QStringLiteral("totalItems")).toInt(), 0);

        const QVariantMap epic = backend.hoards().at(1).toMap();
        QVERIFY(epic.contains(QStringLiteral("gems")));
        const QVariantMap epicGroup = epic.value(QStringLiteral("groups")).toList().first().toMap();
        QCOMPARE(epicGroup.value(QStringLiteral("chance")).toDouble(), 99.0);
        QCOMPARE(epicGroup.value(QStringLiteral("expectedItems")).toInt(), 5);
        QCOMPARE(epicGroup.value(QStringLiteral("rarity")).toString(), QStringLiteral("legendary"));
        QVERIFY(epicGroup.value(QStringLiteral("totalItems")).toInt() >= 5);
    }

    void reportsInvalidEncounterInput()
    {
        Backend backend(4);
        QVERIFY(!backend.generate(QStringLiteral("101x CR 1")));
        QVERIFY(backend.status().contains(QStringLiteral("between 1 and 100")));
        QVERIFY(!backend.generate(QStringLiteral("CR dragon")));
        QVERIFY(backend.status().contains(QStringLiteral("Invalid CR")));
    }

    void exportsGeneratedHoardAsText()
    {
        Backend backend(42);
        QVERIFY(backend.generate(QStringLiteral("CR 20")));

        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString path = directory.filePath(QStringLiteral("hoard.txt"));
        QVERIFY(backend.exportHoard(QUrl::fromLocalFile(path)));
        QVERIFY(!backend.statusError());

        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QString text = QString::fromUtf8(file.readAll());
        QVERIFY(text.startsWith(QStringLiteral("Hoard Generator\n")));
        QVERIFY(text.contains(QStringLiteral("CR 17+")));
        QVERIFY(text.contains(QStringLiteral("Coinage:")));
        QVERIFY(text.contains(QStringLiteral("Gemstones:")));
        QVERIFY(text.contains(QStringLiteral("Creature Magic Items:")));

        const QVariantMap hoard = backend.hoards().first().toMap();
        const QVariantMap coin = hoard.value(QStringLiteral("coins")).toList().first().toMap();
        const QString coinResult = coin.value(QStringLiteral("amount")).toInt() > 0
            ? QStringLiteral("%1 %2")
                .arg(QLocale().toString(coin.value(QStringLiteral("amount")).toInt()))
                .arg(coin.value(QStringLiteral("key")).toString())
            : QStringLiteral("none (roll %1; %2% chance)")
                .arg(coin.value(QStringLiteral("roll")).toInt())
                .arg(coin.value(QStringLiteral("chance")).toInt());
        QVERIFY(text.contains(QStringLiteral("%1: %2")
            .arg(coin.value(QStringLiteral("name")).toString(), coinResult)));

        for (const QVariant &gemValue : hoard.value(QStringLiteral("gems")).toList()) {
            const QVariantMap gem = gemValue.toMap();
            QVERIFY(text.contains(QStringLiteral("%1 (%2) — %3 gp")
                .arg(gem.value(QStringLiteral("name")).toString())
                .arg(gem.value(QStringLiteral("type")).toString())
                .arg(QLocale().toString(gem.value(QStringLiteral("valueGp")).toInt()))));
        }

        const QVariantMap group = hoard.value(QStringLiteral("groups")).toList().first().toMap();
        const QVariantMap drop = group.value(QStringLiteral("drops")).toList().first().toMap();
        QVERIFY(text.contains(drop.value(QStringLiteral("name")).toString()));
        QVERIFY(text.endsWith(QLatin1Char('\n')));
    }

    void rejectsExportWithoutGeneratedHoard()
    {
        Backend backend(42);
        QVERIFY(!backend.exportHoard(QUrl::fromLocalFile(QStringLiteral("hoard.txt"))));
        QVERIFY(backend.statusError());
        QVERIFY(backend.status().contains(QStringLiteral("Generate a hoard")));
    }

    void reportsTextFileWriteErrors()
    {
        Backend backend(42);
        QVERIFY(backend.generate(QStringLiteral("CR 20")));

        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString path = directory.filePath(QStringLiteral("missing/hoard.txt"));
        QVERIFY(!backend.exportHoard(QUrl::fromLocalFile(path)));
        QVERIFY(backend.statusError());
        QVERIFY(backend.status().contains(QStringLiteral("Could not save")));
    }
};

QTEST_GUILESS_MAIN(HordGenTests)
#include "hordgen_tests.moc"
