# HordGen

HordGen is a native Qt/C++ desktop app for creating creature-by-creature magic-item drops and CR-scaled treasure hoards. The same application targets Windows and Linux; its data catalog is embedded in the app, so the generator works offline.

## Features

- Enter individual creatures or groups such as `2x CR 1/4`, `CR 5`, and `4 x 17`, separated by lines or commas.
- Coin and gem hoards are rolled once per represented CR range. Coin chances and dice, gem chances, gem types, and values are unchanged from the web generator.
- Each creature rolls independently for magic items. The chance scales from 3% at CR 1 to 99% at CR 20.
- Typical item quantities progress from one item through CR 10, to two at CR 11–12, three at CR 13–14, four at CR 15–16, and five at CR 17–20. Item rarity follows the CR from common to legendary.
- Low-CR creatures can rarely carry a second item; exceptional hoards above CR 10 can rise to ten items at CR 19–20.
- Results include item descriptions, rarity, item counts, and guide-price or estimated-value notes.
- Export rolled hoards, including coins, gems, and creature magic items, to a text file.
- Includes English, German, and Spanish interface catalogs, follows the system language, and follows Omarchy's language and accent settings when available.

## Linux desktop

### Ubuntu and other Qt 6 Linux desktops

Install the Qt development and QML runtime packages (Ubuntu 24.04 example):

```sh
sudo apt install build-essential qt6-base-dev qt6-declarative-dev \
  qt6-svg-dev qt6-base-dev-tools \
  qml6-module-qtquick qml6-module-qtquick-window \
  qml6-module-qtquick-controls qml6-module-qtquick-layouts \
  qml6-module-qtquick-templates qml6-module-qtquick-dialogs
```

Build and run from the project directory:

```sh
./bin/build
./build/hordgen
```

To install a launcher for the current user:

```sh
./bin/install-user
```

The launcher is installed in `~/.local/share/applications`. The executable is installed in `~/.local/bin`.

### Omarchy

Omarchy can build and install the app as a package:

```sh
./bin/install
```

The launcher will be available from the app launcher after installation.

## Windows

The GitHub Actions workflow builds a portable x64 Windows bundle containing `hordgen.exe` and its required Qt runtime files. It runs on pushes and pull requests; download the `HordGen-Windows-x64` artifact from the workflow run. When a `v*` tag is pushed, the same ZIP is attached to the GitHub release.

The executable needs the neighboring Qt runtime files in the portable ZIP, so keep and extract the complete ZIP together before launching `hordgen.exe`.

## Build and tests

```sh
./bin/build
./bin/test
```

The native Qt implementation is in [src/](./src/). The earlier browser version remains available from [index.html](./index.html) and can be served locally with:

```sh
python3 -m http.server 8000
```

## Data and licenses

The item descriptions and gemstone catalog are embedded from [10 magic items.json](./10%20magic%20items.json). Item values matched from the linked [Magic Arms and Armor Price Guide](https://dnd5etools.com/documents/DnD5eTools.com%20Magic%20Arms%20and%20Armor%20Price%20Guide.pdf) are marked as guide values; unmatched items use rarity-based estimates. The guide provides prices, not full item descriptions.

The desktop application code is MIT-licensed in [LICENSE](./LICENSE). The supplied SRD data license is included in [LICENSES/SRD-5.0-OGL.txt](./LICENSES/SRD-5.0-OGL.txt).

## Keyboard shortcuts

| Key | Action |
| --- | --- |
| `Space` | Generate a hoard when the input is not focused |
| `Ctrl+Enter` | Generate a hoard |
| `?` | Show or hide keyboard help |
| `Q` | Quit when the input is not focused |
