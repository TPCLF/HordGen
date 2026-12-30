# Hoard Generator

A small, local web app for rolling treasure from one or more defeated monster groups. Enter groups such as `2x CR 1/4, CR 5, 3 x 12`; the generator rolls coin and gem hoards once per CR band represented (CR 0–4, 5–10, 11–16, or 17+) and magic items separately for every creature.

## Run locally

From this directory, start a static server:

```sh
python3 -m http.server 8000
```

Then open <http://localhost:8000>. The JSON catalog must be served over HTTP; opening `index.html` directly does not allow the browser to fetch the local data file.

## Roll behavior

Coin chances, amounts, gem chances, and gem values remain unchanged. Magic item chance scales linearly from 3% at CR 1 to 99% at CR 20. A successful creature roll grants the typical quantity for its CR: one item through CR 10, two at CR 11–12, three at CR 13–14, four at CR 15–16, and five at CR 17–20. Item rarity follows those CR bands from common through legendary; a CR 20 creature that finds items receives five legendary items.

At CR 1, there is a 1% overall chance for a creature to carry a second item. Above CR 10, an exceptional-hoard roll can increase the quantity, with its chance and possible maximum count increasing by CR; ten items are possible at CR 19–20. These are configurable rules in [hoard.mjs](./hoard.mjs).

The supplied SRD JSON was copied to [10 magic items.json](./10%20magic%20items.json). Its existing descriptions are preserved; item type, rarity, and price fields were added. Values matched from the linked [Magic Arms and Armor Price Guide](https://dnd5etools.com/documents/DnD5eTools.com%20Magic%20Arms%20and%20Armor%20Price%20Guide.pdf) are marked `price guide`; other items use an approximate rarity-based value. The PDF supplies prices and attunement information, not full descriptions. The item descriptions therefore remain sourced from the provided JSON.

The bundled source license and copyright notice are in [LICENSES/SRD-5.0-OGL.txt](./LICENSES/SRD-5.0-OGL.txt).

## Check

Run the focused parser and generation checks with:

```sh
node --test
```
