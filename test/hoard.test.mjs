import test from "node:test";
import assert from "node:assert/strict";
import {
  generateHoards,
  magicItemChance,
  parseEncounterInput,
  parseCr,
  rarityForCr,
  typicalItemCount,
} from "../hoard.mjs";
import catalog from "../10 magic items.json" with { type: "json" };

test("parses fractional CR and grouped encounter input", () => {
  assert.equal(parseCr("1/4"), 0.25);
  assert.deepEqual(parseEncounterInput("2x CR 1/4, CR 5\n3 x 12"), [
    { count: 2, cr: 0.25 },
    { count: 1, cr: 5 },
    { count: 3, cr: 12 },
  ]);
});

test("rejects malformed or out-of-range groups", () => {
  assert.throws(() => parseEncounterInput("CR dragon"), /Invalid CR/);
  assert.throws(() => parseEncounterInput("101x CR 1"), /between 1 and 100/);
  assert.throws(() => parseCr("31"), /between 0 and 30/);
});

test("generates one hoard for each represented CR band with gem details", () => {
  const hoards = generateHoards(
    [{ count: 2, cr: 1 }, { count: 1, cr: 8 }, { count: 1, cr: 17 }],
    catalog,
    () => 0,
  );
  assert.deepEqual(hoards.map((hoard) => hoard.tier.key), ["low", "mid", "epic"]);
  assert.equal(hoards.length, 3);
  assert.ok(hoards.every((hoard) => hoard.coins.length === 4));
  assert.ok(hoards[0].creatureLoot[0].totalItems >= 1);
  assert.ok(hoards[0].gemRoll.gems.every((gem) => gem.name && gem.type && gem.valueGp));
});

test("magic item chance and typical quantities meet the requested CR progression", () => {
  assert.equal(magicItemChance(1), 3);
  assert.equal(magicItemChance(20), 99);
  assert.equal(typicalItemCount(10), 1);
  assert.equal(typicalItemCount(11), 2);
  assert.equal(typicalItemCount(13), 3);
  assert.equal(typicalItemCount(15), 4);
  assert.equal(typicalItemCount(17), 5);
  assert.equal(rarityForCr(1), "common");
  assert.equal(rarityForCr(20), "legendary");
});

test("CR 1 can have a second item and CR 20 gets five legendary items", () => {
  const cr1SecondItem = generateHoards(
    [{ count: 1, cr: 1 }],
    catalog,
    (() => {
      const rolls = [0.02, 0.2];
      return () => rolls.shift() ?? 0.2;
    })(),
  )[0].creatureLoot[0];
  assert.equal(cr1SecondItem.totalItems, 2);

  const cr20 = generateHoards(
    [{ count: 1, cr: 20 }],
    catalog,
    () => 0.98,
  )[0].creatureLoot[0];
  assert.equal(cr20.chance, 99);
  assert.equal(cr20.totalItems, 5);
  assert.ok(cr20.drops.every((drop) => drop.rarity === "legendary"));
});

test("exceptional hoards can reach ten items at CR 20, but not at CR 10", () => {
  const cr10 = generateHoards(
    [{ count: 1, cr: 10 }],
    catalog,
    () => 0,
  )[0].creatureLoot[0];
  assert.equal(cr10.totalItems, 2);

  const rolls = [0, 0, 0.999];
  const cr20 = generateHoards(
    [{ count: 1, cr: 20 }],
    catalog,
    () => rolls.shift() ?? 0,
  )[0].creatureLoot[0];
  assert.equal(cr20.totalItems, 10);
});

test("variable-rarity spell scrolls can be selected at low and epic CR", () => {
  const scroll = catalog["Magic Items"]["Spell Scroll"];
  const scrollOnlyCatalog = {
    "Magic Items": { "Spell Scroll": scroll },
    Gemstones: catalog.Gemstones,
  };
  const low = generateHoards([{ count: 1, cr: 1 }], scrollOnlyCatalog, () => 0.01);
  const epic = generateHoards([{ count: 1, cr: 20 }], scrollOnlyCatalog, () => 0.98);
  assert.equal(low[0].creatureLoot[0].drops[0].item.name, "Spell Scroll");
  assert.equal(low[0].creatureLoot[0].drops[0].rarity, "common");
  assert.equal(epic[0].creatureLoot[0].drops[0].item.name, "Spell Scroll");
  assert.equal(epic[0].creatureLoot[0].drops[0].rarity, "legendary");
});
