const CR_TIERS = [
  {
    key: "low",
    label: "CR 0–4",
    max: 4,
    gemsChance: 15,
    gemDice: [1, 4],
    gemValues: [10, 50],
    coins: [
      { key: "cp", name: "Copper", chance: 80, dice: [5, 6], multiplier: 1 },
      { key: "sp", name: "Silver", chance: 70, dice: [4, 6], multiplier: 10 },
      { key: "gp", name: "Gold", chance: 50, dice: [3, 6], multiplier: 10 },
      { key: "pp", name: "Platinum", chance: 10, dice: [1, 6], multiplier: 1 },
    ],
  },
  {
    key: "mid",
    label: "CR 5–10",
    max: 10,
    gemsChance: 35,
    gemDice: [1, 6],
    gemValues: [50, 100],
    coins: [
      { key: "cp", name: "Copper", chance: 45, dice: [4, 6], multiplier: 100 },
      { key: "sp", name: "Silver", chance: 65, dice: [4, 6], multiplier: 100 },
      { key: "gp", name: "Gold", chance: 80, dice: [3, 6], multiplier: 100 },
      { key: "pp", name: "Platinum", chance: 25, dice: [1, 6], multiplier: 10 },
    ],
  },
  {
    key: "high",
    label: "CR 11–16",
    max: 16,
    gemsChance: 55,
    gemDice: [2, 6],
    gemValues: [100, 500],
    coins: [
      { key: "cp", name: "Copper", chance: 25, dice: [5, 6], multiplier: 100 },
      { key: "sp", name: "Silver", chance: 40, dice: [4, 6], multiplier: 100 },
      { key: "gp", name: "Gold", chance: 90, dice: [4, 6], multiplier: 1000 },
      { key: "pp", name: "Platinum", chance: 55, dice: [2, 6], multiplier: 100 },
    ],
  },
  {
    key: "epic",
    label: "CR 17+",
    max: Infinity,
    gemsChance: 75,
    gemDice: [3, 6],
    gemValues: [500, 1000, 5000],
    coins: [
      { key: "cp", name: "Copper", chance: 10, dice: [4, 6], multiplier: 1000 },
      { key: "sp", name: "Silver", chance: 25, dice: [6, 6], multiplier: 1000 },
      { key: "gp", name: "Gold", chance: 85, dice: [4, 6], multiplier: 1000 },
      { key: "pp", name: "Platinum", chance: 80, dice: [6, 6], multiplier: 1000 },
    ],
  },
];

const randomInt = (sides, random) => Math.floor(random() * sides) + 1;

function rollDice([count, sides], random) {
  let total = 0;
  for (let die = 0; die < count; die += 1) total += randomInt(sides, random);
  return total;
}

function rollPercent(random) {
  return randomInt(100, random);
}

function rollChance(chance, random) {
  const roll = random() * 100;
  return { roll: Math.floor(roll) + 1, success: roll < chance };
}

export function parseCr(value) {
  const match = value.trim().match(/^(\d+(?:\.\d+)?|\d+\s*\/\s*\d+)$/);
  if (!match) throw new Error(`Invalid CR "${value}". Use a number or fraction such as 1/4.`);
  const cr = match[1].includes("/")
    ? Number(match[1].split("/")[0]) / Number(match[1].split("/")[1])
    : Number(match[1]);
  if (!Number.isFinite(cr) || cr < 0 || cr > 30) {
    throw new Error(`CR "${value}" must be between 0 and 30.`);
  }
  return cr;
}

export function parseEncounterInput(input) {
  const groups = input.split(/[,;\n]+/).map((part) => part.trim()).filter(Boolean);
  if (groups.length === 0) throw new Error("Enter at least one monster group.");
  if (groups.length > 30) throw new Error("Enter no more than 30 monster groups at a time.");

  return groups.map((group) => {
    const match = group.match(/^(?:(\d+)\s*[x×]\s*)?(?:cr\s*)?(.+)$/i);
    if (!match) throw new Error(`Could not read "${group}". Try "2x CR 1/4".`);
    const count = match[1] ? Number(match[1]) : 1;
    if (!Number.isInteger(count) || count < 1 || count > 100) {
      throw new Error(`Group size in "${group}" must be between 1 and 100.`);
    }
    return { count, cr: parseCr(match[2]) };
  });
}

export function getCrTier(cr) {
  return CR_TIERS.find((tier) => cr <= tier.max);
}

function rollCoins(tier, random) {
  return tier.coins.map((coin) => {
    const percentRoll = rollPercent(random);
    const amount = percentRoll <= coin.chance
      ? rollDice(coin.dice, random) * coin.multiplier
      : 0;
    return { ...coin, percentRoll, amount };
  });
}

function rollGems(tier, gemstones, random) {
  const percentRoll = rollPercent(random);
  if (percentRoll > tier.gemsChance) return { percentRoll, gems: [] };
  const count = rollDice(tier.gemDice, random);
  const eligible = gemstones.filter((gem) => tier.gemValues.includes(gem.valueGp));
  if (eligible.length === 0) throw new Error(`No gemstone entries available for ${tier.label}.`);
  const gems = Array.from({ length: count }, () => {
    const gem = eligible[randomInt(eligible.length, random) - 1];
    return { ...gem };
  });
  return { percentRoll, gems };
}

export function magicItemChance(cr) {
  if (cr <= 0) return 0;
  if (cr < 1) return cr * 3;
  return Math.min(99, 3 + ((cr - 1) * 96) / 19);
}

export function typicalItemCount(cr) {
  if (cr <= 10) return 1;
  if (cr <= 12) return 2;
  if (cr <= 14) return 3;
  if (cr <= 16) return 4;
  return 5;
}

export function rarityForCr(cr) {
  if (cr <= 4) return "common";
  if (cr <= 10) return "uncommon";
  if (cr <= 12) return "rare";
  if (cr <= 16) return "very rare";
  return "legendary";
}

function rollCreatureItems(group, items, random) {
  const chance = magicItemChance(group.cr);
  const expectedItems = typicalItemCount(group.cr);
  const rarity = rarityForCr(group.cr);
  const eligible = items.filter((item) => item.rarity?.includes(rarity));
  if (eligible.length === 0) throw new Error(`No ${rarity} items are available in the catalog.`);

  const drops = new Map();
  let creaturesWithItems = 0;
  let totalItems = 0;

  for (let creature = 0; creature < group.count; creature += 1) {
    if (!rollChance(chance, random).success) continue;
    creaturesWithItems += 1;

    let itemCount = expectedItems;
    if (group.cr >= 1 && group.cr <= 10) {
      // Makes the chance of a CR 1 creature carrying a second item 1% overall.
      const secondItemChance = Math.min(100, 1 / chance * 100);
      if (rollChance(secondItemChance, random).success) itemCount += 1;
    } else if (group.cr > 10) {
      const exceptionalHoardChance = Math.min(12.5, (group.cr - 10) * 1.25);
      if (rollChance(exceptionalHoardChance, random).success) {
        const maximumItems = Math.min(
          10,
          expectedItems + Math.ceil((group.cr - 10) / 2),
        );
        itemCount = expectedItems + randomInt(maximumItems - expectedItems, random);
      }
    }

    totalItems += itemCount;
    for (let index = 0; index < itemCount; index += 1) {
      const item = eligible[randomInt(eligible.length, random) - 1];
      const key = `${item.name}:${rarity}`;
      const current = drops.get(key) ?? { item, rarity, count: 0 };
      current.count += 1;
      drops.set(key, current);
    }
  }

  return {
    count: group.count,
    cr: group.cr,
    chance,
    expectedItems,
    rarity,
    creaturesWithItems,
    totalItems,
    drops: [...drops.values()],
  };
}

export function generateHoards(groups, catalog, random = Math.random) {
  const tierGroups = new Map();
  for (const group of groups) {
    const tier = getCrTier(group.cr);
    const current = tierGroups.get(tier.key) ?? { tier, groups: [] };
    current.groups.push(group);
    tierGroups.set(tier.key, current);
  }

  const items = Object.entries(catalog["Magic Items"])
    .filter(([, value]) => Array.isArray(value?.content) && value.rarity)
    .map(([name, value]) => ({ name, ...value }));

  return [...tierGroups.values()].map(({ tier, groups: tierMembers }) => {
    const creatureLoot = tierMembers.map((group) => rollCreatureItems(group, items, random));
    return {
      tier,
      groups: tierMembers,
      coins: rollCoins(tier, random),
      gemRoll: rollGems(tier, catalog.Gemstones, random),
      creatureLoot,
    };
  });
}
