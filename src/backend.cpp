#include "backend.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonValue>
#include <QLocale>
#include <QRegularExpression>
#include <QSaveFile>

#include <algorithm>
#include <cmath>
#include <limits>

namespace {
struct CoinRule {
    const char *key;
    const char *name;
    int chance;
    int dice;
    int sides;
    int multiplier;
};

struct TierRule {
    const char *key;
    const char *label;
    int gemChance;
    int gemDice;
    int gemSides;
    int gemValues[3];
    int gemValueCount;
    CoinRule coins[4];
};

const TierRule kTiers[] = {
    {"low", "CR 0–4", 15, 1, 4, {10, 50, 0}, 2,
     {{"cp", "Copper", 80, 5, 6, 1}, {"sp", "Silver", 70, 4, 6, 10},
      {"gp", "Gold", 50, 3, 6, 10}, {"pp", "Platinum", 10, 1, 6, 1}}},
    {"mid", "CR 5–10", 35, 1, 6, {50, 100, 0}, 2,
     {{"cp", "Copper", 45, 4, 6, 100}, {"sp", "Silver", 65, 4, 6, 100},
      {"gp", "Gold", 80, 3, 6, 100}, {"pp", "Platinum", 25, 1, 6, 10}}},
    {"high", "CR 11–16", 55, 2, 6, {100, 500, 0}, 2,
     {{"cp", "Copper", 25, 5, 6, 100}, {"sp", "Silver", 40, 4, 6, 100},
      {"gp", "Gold", 90, 4, 6, 1000}, {"pp", "Platinum", 55, 2, 6, 100}}},
    {"epic", "CR 17+", 75, 3, 6, {500, 1000, 5000}, 3,
     {{"cp", "Copper", 10, 4, 6, 1000}, {"sp", "Silver", 25, 6, 6, 1000},
      {"gp", "Gold", 85, 4, 6, 1000}, {"pp", "Platinum", 80, 6, 6, 1000}}},
};

}

Backend::Backend(quint32 seed, QObject *parent)
    : QObject(parent),
      m_random(seed == 0 ? QRandomGenerator::global()->generate() : seed)
{
    QFile resource(QStringLiteral(":/data/magic-items.json"));
    if (!resource.open(QIODevice::ReadOnly)) {
        m_status = tr("The bundled magic-item catalog could not be found.");
        m_statusError = true;
        return;
    }

    const QJsonDocument document = QJsonDocument::fromJson(resource.readAll());
    if (!document.isObject() ||
        !document.object().value(QStringLiteral("Magic Items")).isObject() ||
        !document.object().value(QStringLiteral("Gemstones")).isArray()) {
        m_status = tr("The bundled magic-item catalog is invalid.");
        m_statusError = true;
        return;
    }

    m_catalog = document.object();
    m_catalogReady = true;
    m_status = tr("Catalog ready.");
}

bool Backend::parseCr(const QString &text, double *cr, QString *error)
{
    static const QRegularExpression expression(
        QStringLiteral(R"(^\s*(\d+(?:\.\d+)?|\d+\s*/\s*\d+)\s*$)"));
    const auto match = expression.match(text);
    if (!match.hasMatch()) {
        if (error)
            *error = tr("Invalid CR “%1”. Use a number or fraction such as 1/4.").arg(text.trimmed());
        return false;
    }

    const QString value = match.captured(1).remove(QRegularExpression(QStringLiteral("\\s")));
    double parsed = 0;
    if (value.contains(QLatin1Char('/'))) {
        const auto parts = value.split(QLatin1Char('/'));
        const double denominator = parts.at(1).toDouble();
        if (denominator == 0) {
            if (error)
                *error = tr("A CR fraction cannot have a zero denominator.");
            return false;
        }
        parsed = parts.at(0).toDouble() / denominator;
    } else {
        parsed = value.toDouble();
    }

    if (!std::isfinite(parsed) || parsed < 0 || parsed > 30) {
        if (error)
            *error = tr("CR “%1” must be between 0 and 30.").arg(text.trimmed());
        return false;
    }
    if (cr)
        *cr = parsed;
    return true;
}

double Backend::magicItemChance(double cr)
{
    if (cr <= 0)
        return 0;
    if (cr < 1)
        return cr * 3;
    return std::min(99.0, 3.0 + ((cr - 1.0) * 96.0 / 19.0));
}

int Backend::typicalItemCount(double cr)
{
    if (cr <= 10)
        return 1;
    if (cr <= 12)
        return 2;
    if (cr <= 14)
        return 3;
    if (cr <= 16)
        return 4;
    return 5;
}

QString Backend::rarityForCr(double cr)
{
    if (cr <= 4)
        return QStringLiteral("common");
    if (cr <= 10)
        return QStringLiteral("uncommon");
    if (cr <= 12)
        return QStringLiteral("rare");
    if (cr <= 16)
        return QStringLiteral("very rare");
    return QStringLiteral("legendary");
}

int Backend::tierForCr(double cr) const
{
    if (cr <= 4)
        return 0;
    if (cr <= 10)
        return 1;
    if (cr <= 16)
        return 2;
    return 3;
}

QString Backend::crLabel(double cr)
{
    if (std::abs(cr - 0.125) < 0.000001)
        return QStringLiteral("1/8");
    if (std::abs(cr - 0.25) < 0.000001)
        return QStringLiteral("1/4");
    if (std::abs(cr - 0.5) < 0.000001)
        return QStringLiteral("1/2");
    return QString::number(cr, 'g', 4);
}

bool Backend::parseGroups(const QString &input, QList<Group> *groups, QString *error) const
{
    const QStringList tokens = input.split(QRegularExpression(QStringLiteral("[,;\\n]+")),
                                           Qt::SkipEmptyParts);
    if (tokens.isEmpty()) {
        *error = tr("Enter at least one monster group.");
        return false;
    }
    if (tokens.size() > 30) {
        *error = tr("Enter no more than 30 monster groups at a time.");
        return false;
    }

    static const QRegularExpression groupExpression(
        QStringLiteral(R"(^(?:(\d+)\s*[x×]\s*)?(?:cr\s*)?(.+)$)"),
        QRegularExpression::CaseInsensitiveOption);
    for (const QString &token : tokens) {
        const QString text = token.trimmed();
        const auto match = groupExpression.match(text);
        if (!match.hasMatch()) {
            *error = tr("Could not read “%1”. Try “2x CR 1/4”.").arg(text);
            return false;
        }

        Group group;
        if (!match.captured(1).isEmpty()) {
            bool countOk = false;
            group.count = match.captured(1).toInt(&countOk);
            if (!countOk || group.count < 1 || group.count > 100) {
                *error = tr("Group size in “%1” must be between 1 and 100.").arg(text);
                return false;
            }
        }
        if (!parseCr(match.captured(2), &group.cr, error))
            return false;
        group.tier = tierForCr(group.cr);
        groups->append(group);
    }
    return true;
}

int Backend::rollDie(int sides)
{
    return static_cast<int>(m_random.bounded(static_cast<quint32>(sides))) + 1;
}

int Backend::rollDice(int count, int sides)
{
    int total = 0;
    for (int die = 0; die < count; ++die)
        total += rollDie(sides);
    return total;
}

bool Backend::rollChance(double chance)
{
    const quint32 roll = m_random.bounded(10000);
    return roll < static_cast<quint32>(std::clamp(chance, 0.0, 100.0) * 100.0);
}

QVariantList Backend::rollCoins(int tier)
{
    QVariantList coins;
    for (const CoinRule &rule : kTiers[tier].coins) {
        const int percentRoll = rollDie(100);
        const int amount = percentRoll <= rule.chance
            ? rollDice(rule.dice, rule.sides) * rule.multiplier : 0;
        coins.append(QVariantMap{
            {QStringLiteral("key"), QString::fromLatin1(rule.key)},
            {QStringLiteral("name"), QString::fromLatin1(rule.name)},
            {QStringLiteral("chance"), rule.chance},
            {QStringLiteral("roll"), percentRoll},
            {QStringLiteral("amount"), amount},
        });
    }
    return coins;
}

QVariantMap Backend::rollGems(int tier)
{
    const TierRule &rule = kTiers[tier];
    const int percentRoll = rollDie(100);
    QVariantList gems;
    if (percentRoll <= rule.gemChance) {
        const int count = rollDice(rule.gemDice, rule.gemSides);
        const QJsonArray catalogGems = m_catalog.value(QStringLiteral("Gemstones")).toArray();
        QList<QJsonObject> eligible;
        for (const QJsonValue &entry : catalogGems) {
            const QJsonObject gem = entry.toObject();
            for (int i = 0; i < rule.gemValueCount; ++i) {
                if (gem.value(QStringLiteral("valueGp")).toInt() == rule.gemValues[i]) {
                    eligible.append(gem);
                    break;
                }
            }
        }

        for (int i = 0; i < count && !eligible.isEmpty(); ++i) {
            const QJsonObject gem = eligible.at(rollDie(eligible.size()) - 1);
            gems.append(QVariantMap{
                {QStringLiteral("name"), gem.value(QStringLiteral("name")).toString()},
                {QStringLiteral("type"), gem.value(QStringLiteral("type")).toString()},
                {QStringLiteral("valueGp"), gem.value(QStringLiteral("valueGp")).toInt()},
            });
        }
    }
    return {{QStringLiteral("chance"), rule.gemChance},
            {QStringLiteral("roll"), percentRoll},
            {QStringLiteral("gems"), gems}};
}

QString Backend::describeJson(const QJsonValue &value)
{
    if (value.isString())
        return value.toString();
    if (value.isArray()) {
        QStringList parts;
        for (const QJsonValue &entry : value.toArray()) {
            const QString part = describeJson(entry);
            if (!part.isEmpty())
                parts.append(part);
        }
        return parts.join(QLatin1Char('\n'));
    }
    if (!value.isObject())
        return {};

    const QJsonObject object = value.toObject();
    const QJsonObject table = object.value(QStringLiteral("table")).toObject();
    if (!table.isEmpty()) {
        QStringList headers;
        int rowCount = 0;
        for (auto it = table.begin(); it != table.end(); ++it) {
            headers.append(it.key());
            rowCount = std::max(rowCount, static_cast<int>(it.value().toArray().size()));
        }
        QStringList rows;
        for (int row = 0; row < rowCount; ++row) {
            QStringList cells;
            for (auto it = table.begin(); it != table.end(); ++it) {
                const QJsonArray values = it.value().toArray();
                cells.append(QStringLiteral("%1: %2").arg(
                    it.key(), row < values.size() ? values.at(row).toString() : QString()));
            }
            rows.append(cells.join(QStringLiteral(" · ")));
        }
        return headers.join(QStringLiteral(" · ")) + QLatin1Char('\n') +
               rows.join(QLatin1Char('\n'));
    }

    QStringList parts;
    for (auto it = object.begin(); it != object.end(); ++it)
        parts.append(QStringLiteral("%1: %2").arg(it.key(), describeJson(it.value())));
    return parts.join(QLatin1Char('\n'));
}

QVariantMap Backend::itemDrop(const QJsonObject &item, const QString &rarity)
{
    const QJsonObject prices = item.value(QStringLiteral("pricesGp")).toObject();
    const QJsonObject ranges = item.value(QStringLiteral("priceRangesGp")).toObject();
    const QJsonObject bases = item.value(QStringLiteral("priceBasis")).toObject();
    const QJsonArray contents = item.value(QStringLiteral("content")).toArray();
    QStringList descriptionParts;
    for (qsizetype i = 1; i < contents.size(); ++i) {
        const QString description = describeJson(contents.at(i));
        if (!description.isEmpty())
            descriptionParts.append(description);
    }

    return {
        {QStringLiteral("name"), item.value(QStringLiteral("name")).toString()},
        {QStringLiteral("type"), item.value(QStringLiteral("type")).toString()},
        {QStringLiteral("rarity"), rarity},
        {QStringLiteral("price"), prices.value(rarity).toInt()},
        {QStringLiteral("priceRange"), ranges.value(rarity).toArray().toVariantList()},
        {QStringLiteral("priceBasis"), bases.value(rarity).toString()},
        {QStringLiteral("description"), descriptionParts.join(QStringLiteral("\n\n"))},
    };
}

QVariantMap Backend::rollCreatureItems(const Group &group, const QJsonArray &items)
{
    const double chance = magicItemChance(group.cr);
    const int expectedItems = typicalItemCount(group.cr);
    const QString rarity = rarityForCr(group.cr);
    QList<QJsonObject> eligible;
    for (const QJsonValue &entry : items) {
        const QJsonObject item = entry.toObject();
        bool matches = false;
        for (const QJsonValue &itemRarity : item.value(QStringLiteral("rarity")).toArray())
            matches = matches || itemRarity.toString() == rarity;
        if (matches)
            eligible.append(item);
    }

    QVariantList drops;
    QMap<QString, int> dropIndexes;
    int creaturesWithItems = 0;
    int totalItems = 0;
    for (int creature = 0; creature < group.count; ++creature) {
        if (!rollChance(chance))
            continue;
        ++creaturesWithItems;

        int itemCount = expectedItems;
        if (group.cr >= 1 && group.cr <= 10) {
            const double secondItemChance = std::min(100.0, 1.0 / chance * 100.0);
            if (rollChance(secondItemChance))
                ++itemCount;
        } else if (group.cr > 10) {
            const double exceptionalChance = std::min(12.5, (group.cr - 10.0) * 1.25);
            if (rollChance(exceptionalChance)) {
                const int maximumItems = std::min(10, expectedItems +
                    static_cast<int>(std::ceil((group.cr - 10.0) / 2.0)));
                itemCount += rollDie(maximumItems - expectedItems);
            }
        }

        totalItems += itemCount;
        for (int index = 0; index < itemCount; ++index) {
            if (eligible.isEmpty())
                continue;
            const QJsonObject item = eligible.at(rollDie(eligible.size()) - 1);
            const QString name = item.value(QStringLiteral("name")).toString();
            const QString key = name + QLatin1Char(':') + rarity;
            if (dropIndexes.contains(key)) {
                const int existing = dropIndexes.value(key);
                QVariantMap drop = drops.at(existing).toMap();
                drop.insert(QStringLiteral("count"), drop.value(QStringLiteral("count")).toInt() + 1);
                drops[existing] = drop;
            } else {
                QVariantMap drop = itemDrop(item, rarity);
                drop.insert(QStringLiteral("count"), 1);
                dropIndexes.insert(key, drops.size());
                drops.append(drop);
            }
        }
    }

    return {
        {QStringLiteral("count"), group.count},
        {QStringLiteral("cr"), group.cr},
        {QStringLiteral("crLabel"), crLabel(group.cr)},
        {QStringLiteral("chance"), chance},
        {QStringLiteral("expectedItems"), expectedItems},
        {QStringLiteral("rarity"), rarity},
        {QStringLiteral("creaturesWithItems"), creaturesWithItems},
        {QStringLiteral("totalItems"), totalItems},
        {QStringLiteral("drops"), drops},
    };
}

bool Backend::generate(const QString &input)
{
    if (!m_catalogReady) {
        emit changed();
        return false;
    }

    QList<Group> groups;
    QString error;
    if (!parseGroups(input, &groups, &error)) {
        m_status = error;
        m_statusError = true;
        emit changed();
        return false;
    }

    const QJsonObject magicItems = m_catalog.value(QStringLiteral("Magic Items")).toObject();
    QJsonArray items;
    for (auto it = magicItems.begin(); it != magicItems.end(); ++it) {
        QJsonObject item = it.value().toObject();
        if (item.value(QStringLiteral("content")).isArray() &&
            item.value(QStringLiteral("rarity")).isArray()) {
            item.insert(QStringLiteral("name"), it.key());
            items.append(item);
        }
    }

    QVariantList generated;
    for (int tier = 0; tier < 4; ++tier) {
        QList<Group> tierGroups;
        for (const Group &group : groups) {
            if (group.tier == tier)
                tierGroups.append(group);
        }
        if (tierGroups.isEmpty())
            continue;

        QVariantList creatures;
        for (const Group &group : tierGroups)
            creatures.append(rollCreatureItems(group, items));

        QVariantList coins = rollCoins(tier);
        QVariantMap gems = rollGems(tier);
        generated.append(QVariantMap{
            {QStringLiteral("tierLabel"), QString::fromUtf8(kTiers[tier].label)},
            {QStringLiteral("groups"), creatures},
            {QStringLiteral("coins"), coins},
            {QStringLiteral("gemChance"), gems.value(QStringLiteral("chance"))},
            {QStringLiteral("gemRoll"), gems.value(QStringLiteral("roll"))},
            {QStringLiteral("gems"), gems.value(QStringLiteral("gems"))},
        });
    }

    m_hoards = generated;
    m_status = tr("Generated %1 hoard(s) for the CR range(s) represented.").arg(generated.size());
    m_statusError = false;
    emit changed();
    return true;
}

QString Backend::formatHoardText() const
{
    const auto translate = [](const QString &text) {
        const QByteArray source = text.toUtf8();
        return QCoreApplication::translate("Backend", source.constData());
    };

    QStringList lines{tr("Hoard Generator"), QString()};
    const QLocale locale;
    for (const QVariant &hoardValue : m_hoards) {
        const QVariantMap hoard = hoardValue.toMap();
        lines.append(tr("Treasure tier: %1")
            .arg(translate(hoard.value(QStringLiteral("tierLabel")).toString())));
        lines.append(tr("Coinage") + QLatin1Char(':'));
        for (const QVariant &coinValue : hoard.value(QStringLiteral("coins")).toList()) {
            const QVariantMap coin = coinValue.toMap();
            const QString name = translate(coin.value(QStringLiteral("name")).toString());
            const int amount = coin.value(QStringLiteral("amount")).toInt();
            if (amount > 0) {
                lines.append(tr("%1: %2 %3 (roll %4; %5% chance)")
                    .arg(name)
                    .arg(locale.toString(amount))
                    .arg(coin.value(QStringLiteral("key")).toString())
                    .arg(coin.value(QStringLiteral("roll")).toInt())
                    .arg(coin.value(QStringLiteral("chance")).toInt()));
            } else {
                lines.append(tr("%1: none (roll %2; %3% chance)")
                    .arg(name)
                    .arg(coin.value(QStringLiteral("roll")).toInt())
                    .arg(coin.value(QStringLiteral("chance")).toInt()));
            }
        }

        lines.append(tr("Gemstones:"));
        const QVariantList gems = hoard.value(QStringLiteral("gems")).toList();
        if (gems.isEmpty()) {
            lines.append(tr("No gems (roll %1; %2% chance)")
                .arg(hoard.value(QStringLiteral("gemRoll")).toInt())
                .arg(hoard.value(QStringLiteral("gemChance")).toInt()));
        } else {
            for (const QVariant &gemValue : gems) {
                const QVariantMap gem = gemValue.toMap();
                lines.append(tr("%1 (%2) — %3 gp")
                    .arg(gem.value(QStringLiteral("name")).toString())
                    .arg(gem.value(QStringLiteral("type")).toString())
                    .arg(locale.toString(gem.value(QStringLiteral("valueGp")).toInt())));
            }
        }

        lines.append(tr("Creature Magic Items") + QLatin1Char(':'));
        for (const QVariant &groupValue : hoard.value(QStringLiteral("groups")).toList()) {
            const QVariantMap group = groupValue.toMap();
            lines.append(tr("CR %1 — %2/%3 creatures found with items · %4 total · %5% chance each · typical %6 %7")
                .arg(group.value(QStringLiteral("crLabel")).toString())
                .arg(group.value(QStringLiteral("creaturesWithItems")).toInt())
                .arg(group.value(QStringLiteral("count")).toInt())
                .arg(locale.toString(group.value(QStringLiteral("totalItems")).toInt()))
                .arg(locale.toString(group.value(QStringLiteral("chance")).toDouble(), 'f', 1))
                .arg(group.value(QStringLiteral("expectedItems")).toInt())
                .arg(translate(group.value(QStringLiteral("rarity")).toString())));

            const QVariantList drops = group.value(QStringLiteral("drops")).toList();
            if (drops.isEmpty()) {
                lines.append(tr("No creature in this group carried a magic item."));
                continue;
            }
            for (const QVariant &dropValue : drops) {
                const QVariantMap drop = dropValue.toMap();
                const int count = drop.value(QStringLiteral("count")).toInt();
                lines.append(QStringLiteral("  ") + (count > 1
                    ? tr("%1 × %2").arg(drop.value(QStringLiteral("name")).toString()).arg(count)
                    : drop.value(QStringLiteral("name")).toString()));

                const QVariantList range = drop.value(QStringLiteral("priceRange")).toList();
                const QString priceBasis = drop.value(QStringLiteral("priceBasis")).toString();
                const QString priceBasisLabel = priceBasis == QStringLiteral("price guide")
                    ? tr("Price guide") : tr("Rarity estimate");
                QString price;
                if (range.size() > 1 && range.at(0) != range.at(1)) {
                    price = tr("%1–%2 gp")
                        .arg(locale.toString(range.at(0).toInt()))
                        .arg(locale.toString(range.at(1).toInt()));
                } else {
                    price = (priceBasis == QStringLiteral("rarity estimate")
                        ? QStringLiteral("~") : QString())
                        + tr("%1 gp").arg(locale.toString(drop.value(QStringLiteral("price")).toInt()));
                }
                lines.append(QStringLiteral("    ") + tr("%1 · %2 · %3 · %4")
                    .arg(translate(drop.value(QStringLiteral("type")).toString()))
                    .arg(translate(drop.value(QStringLiteral("rarity")).toString()))
                    .arg(price)
                    .arg(priceBasisLabel));

                const QString description = drop.value(QStringLiteral("description")).toString();
                if (!description.isEmpty()) {
                    for (const QString &descriptionLine : description.split(QLatin1Char('\n')))
                        lines.append(QStringLiteral("    ") + descriptionLine);
                }
            }
        }
        lines.append(QString());
    }

    return lines.join(QLatin1Char('\n'));
}

bool Backend::exportHoard(const QUrl &fileUrl)
{
    if (m_hoards.isEmpty()) {
        m_status = tr("Generate a hoard before exporting.");
        m_statusError = true;
        emit changed();
        return false;
    }
    if (!fileUrl.isLocalFile()) {
        m_status = tr("Choose a local file to export the hoard.");
        m_statusError = true;
        emit changed();
        return false;
    }

    QSaveFile file(fileUrl.toLocalFile());
    if (!file.open(QIODevice::WriteOnly)) {
        m_status = tr("Could not save the text file: %1").arg(file.errorString());
        m_statusError = true;
        emit changed();
        return false;
    }

    const QByteArray text = formatHoardText().toUtf8();
    if (file.write(text) != text.size()) {
        m_status = tr("Could not save the text file: %1").arg(file.errorString());
        m_statusError = true;
        emit changed();
        return false;
    }
    if (!file.commit()) {
        m_status = tr("Could not save the text file: %1").arg(file.errorString());
        m_statusError = true;
        emit changed();
        return false;
    }

    m_status = tr("Hoard exported as a text file.");
    m_statusError = false;
    emit changed();
    return true;
}
