# Boomulator

![Boomulator User Interface](docs/screenshot.png)

> [!NOTE]
> **Beta Release:** Boomulator is currently in **beta** and has not yet been extensively tested across all DAWs and platforms. Feedback and bug reports are very welcome.

---

**Boomulator** is a cross-platform kick drum synthesizer audio plugin (**VST3**, **AU**, **LV2**, and **Standalone**) for **Linux**, **macOS (Universal)**, and **Windows**, built with C++17 and [JUCE](https://juce.com/).

Structured around the three temporal stages of a kick drum — **1 Click** (transient attack), **2 Punch** (sine pitch/amplitude sweep + harmonic Oscillator 2), and **3 Tail** (clean, post-drive low-end sustain) — Boomulator pairs focused analog-inspired synthesis with 2×-oversampled saturation, an optional hybrid sample layer, MIDI note/channel filtering with MIDI Learn, and a live triggered oscilloscope with envelope overlays.

## Features

- **Three-Phase Kick Architecture**
  - **1 Click (Transient):** Noise Burst, Sine Ping, or Hybrid click generator with dedicated Level, Decay, Frequency, Lowpass, Pre-Body Position offset (`0 – 12 ms`), and `PRE-DRIVE` routing.
  - **2 Punch (Sine + Osc 2):** Phase-resettable sine core with logarithmic Pitch Envelope (`Start`, `Base`, `Decay`, `Curve`, `Snap to Note`), full Amplitude Envelope (`Attack`, `Hold`, `Decay`, `Curve`), and a phase-locked harmonic **Oscillator 2** (Triangle / bandlimited PolyBLEP Sawtooth) with Mix control.
  - **3 Tail (Clean Low-End):** Independent post-drive sine tail (`Level`, `Decay`) that carries clean sub energy beneath heavily driven kicks without losing weight.
  - **Click-Free 4-Voice Choke:** Rapid 4 ms micro-fade voice stealing prevents clicks and bass phase cancellation during fast double kicks.
- **Character, Filtering & Mastering**
  - **Body Filter (Pre-Drive):** Zero-delay feedback (TPT/Cytomic) State Variable Lowpass with Resonance, bipolar Filter Envelope (`Amount`, `Decay`), and Sub Highpass cleanup.
  - **2×-Oversampled Saturation (`DRIVE` Tab):** Four selectable curves (**Soft Clip**, **Tube**, **Tape**, **Hard Clip**) with a live transfer-curve display, DC blocking, automatic gain compensation, separate **`DRIVE`** and **`MIX`** controls, and a **Post-Drive Lowpass** filter.
  - **Master & Metering:** Unified top **Master** section featuring Output Gain with **Output Lock** (padlock toggle to preserve monitoring level across presets), selectable **Output Protection** (`Off`, `Soft Clip`, `-0.3 dBFS` Brickwall `Limiter`), and integrated real-time stereo **Peak / RMS** metering with Peak Hold.
- **Hybrid Sample Layer**
  - Drag-and-drop or browse WAV, AIFF, FLAC, and OGG samples with live waveform preview, visual **`START`** and **`LENGTH`** playback window markers (with click-free micro-fades), **`DECAY`**, **`PITCH`** (`±12 st`), **`LEVEL`**, 4th-order Linkwitz-Riley **`MONO BELOW`** (`Off / 15 – 300 Hz`) for stereo samples, and **`PRE-DRIVE`** routing.
- **MIDI Routing, Performance & Workflow**
  - Dedicated **`MIDI`** tab with **All Notes / Single Note** trigger filter, 128-note selector, one-click **`MIDI LEARN`**, **MIDI Channel** filter (`Omni` / `Ch 1 – 16`), **`KEYTRACK`** for chromatic 808 basslines, and a live **MIDI Monitor**.
  - MIDI filter settings stay intact when browsing presets while persisting in your DAW project.
  - **`PERFORMANCE`** tab with **Velocity** sensitivity to Level, Pitch, and Click plus subtle analog **Variation** (Humanize).
  - Real-time triggered **Oscilloscope** with `CLICK`, `PITCH`, `AMP`, and `TAIL` overlays (click anywhere or press `Space` to audition), live **Signal Flow** diagram tab, **A/B** comparison, toggleable hover tooltips (`?`), and proportional UI scaling (`80% – 200%`).
- **External XML Preset System**
  - **32 curated factory presets** across 6 categories (*Club & House*, *808 & Sub*, *Techno & Heavy*, *Hip-Hop & Lo-Fi*, *Pop, Funk & Acoustic*, *Electro & FX*), auto-seeded as readable XML files with recursive subfolder support, `SAVE` dialog, and `Restore Factory Presets`.

---

## Detail Tabs

The lower detail bay keeps secondary sound-shaping, saturation, hybrid sampling, performance response, MIDI routing, and signal inspection cleanly organized into seven signal-flow-ordered tabs (**`CLICK` · `FILTER` · `DRIVE` · `SAMPLE` · `PERFORMANCE` · `MIDI` · `SIGNAL`**; the `CLICK` tab is shown in the main view above):

| Punch Filter | Saturation (`DRIVE`) |
| :---: | :---: |
| ![Filter Tab](docs/screenshot-filter.png) | ![Drive Tab](docs/screenshot-drive.png) |
| *Pre-drive resonant Lowpass, Sub Highpass, and bipolar Filter Envelope.* | *Live transfer curve (`Soft Clip`, `Tube`, `Tape`, `Hard Clip`), Drive, Mix, and Post-Drive Lowpass.* |

| Sample Layer | Performance |
| :---: | :---: |
| ![Sample Tab](docs/screenshot-sample.png) | ![Performance Tab](docs/screenshot-performance.png) |
| *Drag & drop WAV/AIFF/FLAC/OGG with Start/Length markers and `MONO BELOW` crossover.* | *Velocity sensitivity to Level, Pitch, and Click plus subtle analog Variation (Humanize).* |

| MIDI Routing & Learn | Live Signal Flow |
| :---: | :---: |
| ![MIDI Tab](docs/screenshot-midi.png) | ![Signal Flow Tab](docs/screenshot-signal.png) |
| *All/Single Note filter, MIDI Learn, Channel filter, Keytrack, and live MIDI Monitor.* | *Real-time block diagram reflecting active layers, pre/post-drive routing, and base tuning.* |

---

## Controls

| Section | Parameters |
| :--- | :--- |
| **1 CLICK** | `Type` (Noise Burst / Sine Ping / Hybrid), `LEVEL`, `DECAY` |
| **2 PUNCH · PITCH** | `SNAP` (Snap to Note), `PHASE RESET`, `START` (50 – 1200 Hz), `BASE` (25 – 160 Hz), `DECAY` (4 – 450 ms), `CURVE` (Exp / Lin / Log) |
| **2 PUNCH · AMP** | `DECAY` (25 – 2500 ms), `CURVE`, `ATTACK` (0 – 5 ms), `HOLD` (0 – 250 ms) |
| **2 PUNCH · OSC 2** | `WAVEFORM` (Triangle / Sawtooth), `MIX` |
| **3 TAIL** | `LEVEL`, `DECAY` (40 – 3500 ms, Post-Drive) |
| **MASTER** | `Protect` (Off / Soft Clip / Limiter), `Output Lock` (padlock), `OUTPUT` (-24 – +6 dB), Stereo Peak/RMS Meter |
| **CLICK Tab** | `PRE-DRIVE`, `FREQUENCY`, `LOWPASS`, `POSITION` (In Body – Pre 12 ms) |
| **FILTER Tab** | `LOWPASS`, `RESONANCE`, `HIGHPASS`, `ENV AMOUNT`, `ENV DECAY` |
| **DRIVE Tab** | Live Transfer Curve, `Mode` (Soft Clip / Tube / Tape / Hard Clip), `DRIVE`, `MIX`, `LOWPASS` (300 Hz – 20 kHz) |
| **SAMPLE Tab** | Sample Drop/Load Slot, `PRE-DRIVE`, `LEVEL`, `START`, `LENGTH`, `DECAY`, `PITCH`, `MONO BELOW` (Off / 15 – 300 Hz) |
| **PERFORMANCE Tab** | `TO LEVEL`, `TO PITCH`, `TO CLICK`, `VARIATION` |
| **MIDI Tab** | `NOTE MODE` (All Notes / Single Note), `TRIGGER NOTE`, `LEARN`, `CHANNEL`, `KEYTRACK`, Live MIDI Monitor |
| **SIGNAL Tab** | Live block diagram reflecting active stages, pre/post-drive routing, and base tuning |

---

## External XML Presets

Presets are stored as human-readable `.xml` files (`<BoomulatorPreset>`) in your user configuration directory:

- **Linux:** `~/.config/Haba the Jut/Boomulator/Presets/` *(respects `$XDG_CONFIG_HOME`)*
- **macOS:** `~/Library/Application Support/Haba the Jut/Boomulator/Presets/`
- **Windows:** `%APPDATA%\Haba the Jut\Boomulator\Presets\`

On first launch, all 32 factory presets are automatically exported into categorized subfolders along with an empty `User/` folder. Any subfolder hierarchy you create inside `Presets/` automatically appears as nested submenus the next time you open the preset menu.

---

## Formats

- VST3 (Linux, macOS, Windows)
- LV2 (Linux, macOS, Windows)
- AU (macOS)
- Standalone (Linux, macOS, Windows)

## Downloads & Installation

Prebuilt binaries for **Linux (`x86_64`)**, **macOS (Universal `arm64` + `x86_64`, macOS 11+)**, and **Windows (`x86_64`)** are available on the [Releases](https://github.com/HagenBarz/Boomulator/releases) page as `.zip` archives with matching `.sha256` checksum files.

### Linux (`x86_64`)

```bash
unzip Boomulator-vX.Y.Z-linux-x86_64.zip
cd Boomulator-vX.Y.Z-linux-x86_64
./install.sh
```

Supports `--vst3-only`, `--lv2-only`, `--uninstall`, and `sudo ./install.sh --system`.

Manual plugin folders:
- **VST3:** `~/.vst3/Haba the Jut/`
- **LV2:** `~/.lv2/`
- **Standalone:** `~/.local/bin/Boomulator`

### macOS (Universal `arm64` + `x86_64`)

```bash
unzip Boomulator-vX.Y.Z-macos-universal.zip
cd Boomulator-vX.Y.Z-macos-universal
./install.sh
```

Release builds are ad-hoc signed (not Apple-notarized); `./install.sh` automatically clears `com.apple.quarantine`. Use `./install.sh --uninstall` to remove.

Manual plugin folders:
- **VST3:** `~/Library/Audio/Plug-Ins/VST3/Haba the Jut/`
- **AU:** `~/Library/Audio/Plug-Ins/Components/`
- **LV2:** `~/Library/Audio/Plug-Ins/LV2/`
- **Standalone:** `/Applications/Boomulator.app`

### Windows (`x86_64`)

Extract `Boomulator-vX.Y.Z-windows-x86_64.zip` and right-click `install.bat` → **Run as administrator** (use `uninstall.bat` to remove).

Manual plugin folders:
- **VST3:** `C:\Program Files\Common Files\VST3\Haba the Jut\`
- **LV2:** `C:\Program Files\Common Files\LV2\`
- **Standalone:** `Standalone\Boomulator.exe`

### Verifying Checksums

```bash
# Linux
sha256sum -c Boomulator-vX.Y.Z-linux-x86_64.sha256

# macOS
shasum -a 256 -c Boomulator-vX.Y.Z-macos-universal.sha256
```

```powershell
# Windows (PowerShell)
Get-FileHash .\Boomulator-vX.Y.Z-windows-x86_64.zip -Algorithm SHA256
Get-Content .\Boomulator-vX.Y.Z-windows-x86_64.sha256
```

## Building from Source

### CMake (Recommended, Cross-Platform)

Requirements:

- CMake 3.22+
- A C++17 compiler (GCC/Clang on Linux, Xcode/Clang on macOS, MSVC on Windows)
- JUCE 9 (fetched automatically via CMake `FetchContent`, or pass a local checkout via `-DJUCE_DIR=/path/to/JUCE`)

Configure and build (Release):

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

The built plugins are written to `build/Boomulator_artefacts/Release/`. To automatically copy plugins to your plugin directories after building (including VST3 into `.../VST3/Haba the Jut/`), add `-DPLUGIN_COPY_AFTER_BUILD=ON`.

---

## Credits & Third-Party Libraries

- **[JUCE Framework](https://juce.com/) ([GitHub](https://github.com/juce-framework/JUCE))**  
  Cross-platform C++ audio plugin and GUI framework by Raw Material Software Limited.  
  *License: GNU General Public License v3.0 (GPL-3.0) / JUCE Commercial License.*

- **[Steinberg VST3 Interface](https://www.steinberg.net/)**  
  VST is a registered trademark of Steinberg Media Technologies GmbH.

---

## License

Because this project uses the open-source edition of the **JUCE** framework, it is distributed under the **[GNU General Public License v3.0 (GPL-3.0)](LICENSE)**.

---

## Author

**Hagen Barz** – [hagenbarz.de](https://hagenbarz.de)
