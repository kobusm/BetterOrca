# BetterOrca: OrcaSlicer with fine layers for macOS

BetterOrca is a Mac version of [OrcaSlicer with fine layers](https://github.com/I-changed-a-thing/OrcaSlicer), an experimental fork of [OrcaSlicer](https://github.com/OrcaSlicer/OrcaSlicer).

**Version 1.1.3**, based on OrcaSlicer 2.6.0-dev.

Fine layers print only the outside of a part in thin layers, for example 0.05 mm. The inside keeps thick, fast layers. Slopes, curves and small text look much smoother, without the print time of a fully fine print.

![The same grip printed with normal layers and with fine layers](docs/fine-layers-preview/grip.jpg)

> **This is an unofficial test version.** It is not made or supported by the OrcaSlicer team or by the author of fine layers. Please don't report its problems to them. The official OrcaSlicer is at [orcaslicer.com](https://www.orcaslicer.com/).

## What is different from the original fork

- It builds as a separate Mac app called BetterOrca, with its own settings and login, so it can sit next to a normal OrcaSlicer.
- A script signs the app and packs it in a DMG.
- When Bambu's network plug-in refuses a print job, the app explains why and what you can do instead.

Fine layers themselves are unchanged. For Windows, use the [original fork](https://github.com/I-changed-a-thing/OrcaSlicer).

## Install

You need an Apple silicon Mac with macOS 12 or later.

1. Download the DMG from the [latest release](https://github.com/kobusm/BetterOrca/releases/latest) and open it.
2. Drag BetterOrca to Applications, then open it. The download is signed and notarized by Apple.

Help and the privacy notice are at [cingo-apps.pages.dev/betterorca](https://cingo-apps.pages.dev/betterorca/).

## Build it yourself

You need an Apple silicon Mac with Xcode and [Homebrew](https://brew.sh), and about 10 GB of free space. Intel Macs are untested. Keep the source outside folders that sync, such as Dropbox or iCloud Drive.

```bash
git clone https://github.com/kobusm/BetterOrca.git
cd BetterOrca
brew install cmake ninja ccache automake texinfo libtool pkgconf gettext yasm nasm
./build_release_macos.sh -x -j 3
./scripts/package_macos_app.sh
open build/arm64/BetterOrca_Mac_arm64.dmg
```

Then drag BetterOrca to Applications.

BetterOrca does not update itself.

BetterOrca keeps its settings in `~/Library/Application Support/BetterOrca`. To use your own presets, export them in your normal OrcaSlicer with **File > Export > Export Preset Bundle**, then load them here with **File > Import > Import Configs**.

To remove it, delete the app and that folder.

## Use fine layers

**On the whole part:** switch the Process panel to Advanced, then set **Quality > Fine layers > Fine layer height** to `0.05`.

**Only where you want them:**

1. Select your model and open the **Fine layers** tool in the toolbar above it.
2. Paint the areas, or choose **Walls with visible layer steps** and click **Apply suggestion**.
3. Turn off **Overhangs**. In the original author's test, overhangs looked better with normal layers.
4. Slice. Fine layers have their own colour in the preview.

![The fine layers tool with its heat map](docs/fine-layers-preview/tool.png)

| Use it for | Skip it for |
|---|---|
| Slopes, domes and roundings | Straight walls |
| Small text | Large letters |
| Threads | Overhangs |

## Before you print

- This is experimental. Start with a small print and look at the preview first.
- The original author has only printed PLA on an Elegoo Neptune 4 with a 0.4 mm nozzle.
- If the fine areas look thin or have gaps, raise **Fine layer flow ratio** a little.

![Small text: fine layers on the left, normal layers on the right](docs/fine-layers-preview/small-text.jpg)

## Bambu Lab printers

Bambu's network plug-in can refuse print jobs from this app with error `-26`. This also happens with the official OrcaSlicer. You can still print in one of these ways:

- Use **Export plate sliced file**, open the file in Bambu Studio and print it there without slicing again.
- Print over LAN. This needs all three: **LAN Only mode** on the printer, the separate **Developer mode** below it, and the network plug-in version marked **(legacy)** in **Preferences > Online**. If the printer still refuses the print, turn Developer mode off and on again. LAN Only mode turns off cloud printing, and Developer mode removes the printer's authorization check, so use it only on a network you trust.
- Copy the exported file to the printer's storage and start it on the printer.

The window for connecting with an IP and access code remembers the last printer: its address, serial number, model and access code, even after you log it out. They are stored unencrypted in the settings folder.

The search button next to the IP field looks for Bambu printers on the local network. If there is more than one address to choose from, the field becomes a list with the saved address first.

It also takes a **VPN address**, for printing while you are away. BetterOrca tries the local IP first and uses the VPN address when the printer does not answer there.

With an AMS lite, the filaments on the **Prepare** page are arranged like its spools.

## Source and license

Fine layers were made by [I-changed-a-thing](https://github.com/I-changed-a-thing/OrcaSlicer), who also took the pictures on this page. How they work is described in [docs/HLSD/fine-layers.md](docs/HLSD/fine-layers.md).

All credit for OrcaSlicer goes to its team and contributors, and to Bambu Studio, PrusaSlicer and Slic3r, which it is based on. BetterOrca is licensed under the [GNU AGPL v3](LICENSE.txt), like OrcaSlicer.
