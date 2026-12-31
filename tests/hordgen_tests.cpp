#include <QtTest>

#include "backend.h"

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
};

QTEST_GUILESS_MAIN(HordGenTests)
#include "hordgen_tests.moc"
