import { generateHoards, parseEncounterInput } from "./hoard.mjs";

const form = document.querySelector("#hoard-form");
const input = document.querySelector("#encounters");
const button = document.querySelector("#generate");
const status = document.querySelector("#status");
const results = document.querySelector("#results");
let catalog;

function makeElement(tag, className, text) {
  const element = document.createElement(tag);
  if (className) element.className = className;
  if (text !== undefined) element.textContent = text;
  return element;
}

function formatGroup(group) {
  const cr = group.cr === 0.125 ? "1/8" : group.cr === 0.25 ? "1/4" : group.cr === 0.5 ? "1/2" : group.cr;
  return `${group.count} × CR ${cr}`;
}

function renderCoins(hoard) {
  const list = makeElement("ul", "coin-list");
  for (const coin of hoard.coins) {
    const row = makeElement("li", "loot-row");
    const label = makeElement("span", "", `${coin.name} (${coin.chance}% chance)`);
    const amount = coin.amount
      ? `${coin.amount.toLocaleString()} ${coin.key}`
      : `None · rolled ${coin.percentRoll}`;
    row.append(label, makeElement("strong", "", amount));
    list.append(row);
  }
  return list;
}

function renderGems(hoard) {
  const list = makeElement("ul", "gem-list");
  for (const gem of hoard.gemRoll.gems) {
    const row = makeElement("li", "loot-row");
    row.append(
      makeElement("span", "", `${gem.name} · ${gem.type}`),
      makeElement("strong", "", `${gem.valueGp.toLocaleString()} gp`),
    );
    list.append(row);
  }
  return list;
}

function formatDescription(value) {
  if (typeof value === "string") return value;
  if (Array.isArray(value)) return value.map(formatDescription).filter(Boolean).join("\n");
  if (value && typeof value === "object") {
    if (value.table && typeof value.table === "object") {
      const columns = Object.entries(value.table);
      const rowCount = Math.max(0, ...columns.map(([, values]) => values.length));
      return Array.from({ length: rowCount }, (_, index) =>
        columns.map(([heading, values]) => `${heading}: ${values[index] ?? ""}`).join(" · "),
      ).join("\n");
    }
    return Object.entries(value)
      .map(([heading, detail]) => `${heading}: ${formatDescription(detail)}`)
      .join("\n");
  }
  return "";
}

function renderItemDrop(drop) {
  const { item, rarity, count } = drop;
  const section = makeElement("section", "magic-item");
  section.append(makeElement("h3", "", `${item.name}${count > 1 ? ` × ${count}` : ""}`));
  const meta = makeElement("div", "item-meta");
  const price = item.pricesGp?.[rarity];
  const range = item.priceRangesGp?.[rarity];
  const basis = item.priceBasis?.[rarity];
  meta.append(makeElement("span", "", item.type));
  meta.append(makeElement("span", "", rarity));
  const priceText = range?.[0] !== range?.[1]
    ? `${range[0].toLocaleString()}–${range[1].toLocaleString()} gp · ${basis}`
    : `${basis === "rarity estimate" ? "~" : ""}${price?.toLocaleString() ?? "Priceless"}${price ? " gp" : ""} · ${basis}`;
  meta.append(makeElement("span", "", priceText));
  section.append(meta);
  const description = formatDescription(item.content.slice(1));
  if (description) section.append(makeElement("p", "item-description", description));
  return section;
}

function renderCreatureLoot(hoard) {
  const section = makeElement("section", "creature-loot");
  section.append(makeElement("h3", "creature-loot-title", "Creature Magic Items"));
  for (const group of hoard.creatureLoot) {
    const groupSection = makeElement("div", "creature-group");
    const summary = makeElement("div", "creature-summary");
    const details = makeElement(
      "span",
      "",
      `${group.creaturesWithItems}/${group.count} creatures found with items · ${group.totalItems} total · ${group.chance.toFixed(1)}% chance each · typical ${group.expectedItems} ${group.rarity}`,
    );
    summary.append(
      makeElement("strong", "", `CR ${group.cr}`),
      details,
    );
    groupSection.append(summary);
    if (group.drops.length) {
      groupSection.append(...group.drops.map(renderItemDrop));
    } else {
      groupSection.append(makeElement("p", "no-item", "No creature in this group carried a magic item."));
    }
    section.append(groupSection);
  }
  return section;
}

function renderHoard(hoard, index) {
  const article = makeElement("article", "hoard-card");
  const header = makeElement("header", "hoard-head");
  const title = makeElement("div");
  title.append(
    makeElement("h2", "", `Hoard ${index + 1}`),
    makeElement("p", "", hoard.groups.map(formatGroup).join(" · ")),
  );
  header.append(title, makeElement("span", "tier-badge", hoard.tier.label));
  article.append(header);

  const grid = makeElement("div", "loot-grid");
  const coins = makeElement("section", "loot-section");
  coins.append(makeElement("h3", "", "Coinage"), renderCoins(hoard));
  const gems = makeElement("section", "loot-section");
  gems.append(makeElement("h3", "", `Gems · ${hoard.tier.gemsChance}% chance`));
  if (hoard.gemRoll.gems.length) gems.append(renderGems(hoard));
  else gems.append(makeElement("p", "empty-note", `None · rolled ${hoard.gemRoll.percentRoll}`));
  grid.append(coins, gems);
  article.append(grid, renderCreatureLoot(hoard));
  return article;
}

async function loadCatalog() {
  const response = await fetch("./10%20magic%20items.json");
  if (!response.ok) throw new Error(`Catalog request failed (${response.status}).`);
  const data = await response.json();
  if (!data["Magic Items"] || !Array.isArray(data.Gemstones)) {
    throw new Error("The item catalog is missing required item or gemstone data.");
  }
  return data;
}

form.addEventListener("submit", (event) => {
  event.preventDefault();
  try {
    const groups = parseEncounterInput(input.value);
    const hoards = generateHoards(groups, catalog);
    results.replaceChildren(...hoards.map(renderHoard));
    status.classList.remove("error");
    status.textContent = `Generated ${hoards.length} hoard${hoards.length === 1 ? "" : "s"} for the CR range${hoards.length === 1 ? "" : "s"} represented.`;
  } catch (error) {
    status.classList.add("error");
    status.textContent = error instanceof Error ? error.message : "Could not generate the hoard.";
  }
});

try {
  catalog = await loadCatalog();
  button.disabled = false;
  status.textContent = "Catalog ready.";
} catch (error) {
  status.classList.add("error");
  status.textContent = error instanceof Error
    ? `${error.message} Start this folder with a local web server (see README).`
    : "Unable to load the item catalog.";
}
