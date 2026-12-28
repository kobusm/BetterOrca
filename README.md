# OrcaSlicer with fine layers (preview)

Fine layers print only the outside of a part in thin layers, for example 0.05 mm. The inside keeps thick, fast layers. Slopes, curves and small text look much smoother, without the print time of a fully fine print.

## [⬇ Download for Windows](https://github.com/I-changed-a-thing/OrcaSlicer/releases/latest)

![The same grip printed with normal layers and with fine layers](docs/fine-layers-preview/grip.jpg)

> **This is an unofficial test version.** It is made by me, not by the OrcaSlicer team. Please don't report its problems to them. The official OrcaSlicer is at [orcaslicer.com](https://www.orcaslicer.com/). My goal is to get fine layers into the official version.

## Install

You need 64-bit Windows 10 or 11.

1. Open the [download page](https://github.com/I-changed-a-thing/OrcaSlicer/releases/latest) and download the file `OrcaSlicer-fine-layers-Windows-x64.zip`.
2. Right-click the zip file and choose **Extract All**.
3. Open the new folder and start `orca-slicer.exe`.

Windows may show a blue warning, because this version is not signed. If you downloaded it from this page, click **More info**, then **Run anyway**.

It does not replace your normal OrcaSlicer. It keeps its own settings in its `data_dir` folder, so you set up your printer once more. To use your own presets, export them in your normal OrcaSlicer with **File > Export > Export Preset Bundle**, then load them here with **File > Import > Import Configs**.

To remove it, delete the folder.

## Build it for macOS

You need an Apple silicon Mac with Xcode, and [Homebrew](https://brew.sh). Keep the source outside folders that sync, such as Dropbox or iCloud Drive.

```bash
brew install cmake ninja ccache automake texinfo libtool pkgconf gettext yasm nasm
./build_release_macos.sh -x -j 3
./scripts/package_macos_app.sh
```

This makes `build/arm64/BetterOrca_Mac_arm64.dmg`. The app is called BetterOrca and keeps its settings in `~/Library/Application Support/BetterOrca`, apart from a normal OrcaSlicer. It does not update itself.

## Use fine layers

**On the whole part:** set **Quality > Fine layers > Fine layer height** to `0.05`.

**Only where you want them:**

1. Select your model and open the **Fine layers** tool in the toolbar above it.
2. Paint the areas, or choose **Walls with visible layer steps** and click **Apply suggestion**.
3. Turn off **Overhangs**. In my test, overhangs looked better with normal layers.
4. Slice. Fine layers have their own colour in the preview.

![The fine layers tool with its heat map](docs/fine-layers-preview/tool.png)

| Use it for | Skip it for |
|---|---|
| Slopes, domes and roundings | Straight walls |
| Small text | Large letters |
| Threads | Overhangs |

## Before you print

- This is experimental. Start with a small print and look at the preview first.
- I have only printed PLA on an Elegoo Neptune 4 with a 0.4 mm nozzle.
- If the fine areas look thin or have gaps, raise **Fine layer flow ratio** a little.

![Small text: fine layers on the left, normal layers on the right](docs/fine-layers-preview/small-text.jpg)

## Source and license

This is [OrcaSlicer](https://github.com/OrcaSlicer/OrcaSlicer) with fine layers added. All credit for OrcaSlicer goes to its team and contributors, and to Bambu Studio, PrusaSlicer and Slic3r, which it is based on. It is licensed under the [GNU AGPL v3](LICENSE.txt), like OrcaSlicer.

GitHub builds the download from the code on this page. How fine layers work is described in [docs/HLSD/fine-layers.md](docs/HLSD/fine-layers.md).
