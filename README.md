# Loop Bro 🎸

An intelligent, auto-triggered guitar audio looper and phrase capture plugin (**VST3**, **AU**, and **macOS Standalone app**) built with **C++20** and **JUCE 8**.

Loop Bro is designed for guitarists who want hands-free riff capture: plug your guitar into your audio interface, arm the plugin, and just play. Loop Bro continuously buffers incoming audio, catches the pick attack transient, prepends a configurable pre-roll window, automatically finishes recording when your strum amplitude dies down, and (with the companion Max for Live device) drops the clip directly into the next empty Ableton Live clip slot and launches it.

---

## Features

- **Hands-Free Auto-Capture**: Armed state continuously monitors input signal using a fast-attack envelope follower. The moment amplitude crosses `Start Threshold`, recording triggers immediately.
- **Configurable Pre-Roll Ring Buffer (`0–2000 ms`)**: Never misses the pick attack transient or slide-in. Pre-roll audio is prepended with a smooth 3 ms raised-cosine fade-in to eliminate starting clicks.
- **Automatic Tail Trimming with Anti-Click Fade**: When amplitude stays below `Stop Threshold` for `Stop Hold ms`, Loop Bro stops recording, automatically trims off the trailing silence, and applies a 15 ms cosine fade-out over natural decay.
- **Early Stop Capture**: Clicking `STOP REC` / disarming while recording automatically finalizes and trims the take cleanly with anti-click crossfades.
- **Clean Re-Arm Protection**: Dynamic reset of envelope followers, pre-roll buffers, and cached levels when arming prevents lingering decay tails from falsely triggering new captures.
- **Monitor-Off Ableton Workflow**: `LoopBroControl.amxd` automatically toggles the Ableton track's Monitor to `In` while Armed/Recording (with Loop Bro's output muted to prevent doubled guitar) and flips it back to `Off` once captured so track clips play normally.
- **Auto Clip-Slot Insertion & Launch**: Once a take completes, Loop Bro saves a deduplicated 24-bit WAV take persistently to `~/Music/LoopBro/Takes/` and `LoopBroControl.amxd` automatically inserts it into the next empty Session View clip slot (creating a new scene if needed), enables looping, and immediately launches it.
- **Selectable Warp Mode & Auto BPM**: Choose any Ableton Live warp mode (`Beats`, `Tones`, `Texture`, `Re-Pitch`, `Complex`, `Complex Pro`, default **`Complex Pro`**) for newly captured clips, and toggle **Auto BPM** (default **`On`**) to automatically update Live's project tempo from Ableton's built-in Auto-Warp tempo detection.
- **Minimal Capture-Only UI**: Streamlined interface focused solely on `ARM`, the live dB level meter with threshold markers, waveform preview / drag-to-DAW, and the 4 detection knobs.
- **Visual Threshold Metering**: Real-time dB level meter with color-coded marker lines for Start Threshold (Amber) and Stop Threshold (Green) makes calibration effortless.

---

## Controls

| Parameter | Range | Default | Description |
|---|---|---|---|
| **Start Threshold** | `-80.0 dB` to `0.0 dB` | `-30.0 dB` | Amplitude required to trigger recording on the first strum. |
| **Stop Threshold** | `-80.0 dB` to `0.0 dB` | `-48.0 dB` | Amplitude level below which the signal must drop to initiate stopping. |
| **Pre-Roll** | `0 ms` to `2000 ms` | `50 ms` | Duration of audio prior to the trigger to prepend to the clip. |
| **Stop Hold** | `50 ms` to `10000 ms` | `500 ms` | How long amplitude must remain below Stop Threshold before finishing recording. |

---

## Installation & Build Instructions

### Prerequisites
- macOS 12+ (Apple Silicon or Intel)
- CMake 3.22+ (`brew install cmake`)
- Xcode or Apple Command Line Tools (`xcode-select --install`)
- Python 3.8+ (for building the Max for Live device)
- Ableton Live 12+ (for `create_audio_clip` auto clip-slot insertion)

### Building from Source
```bash
# Clone the repository
git clone https://github.com/your-username/loop-bro.git
cd loop-bro

# Configure CMake (fetches JUCE 8 automatically)
cmake -B build -DCMAKE_BUILD_TYPE=Release

# Build all plugin formats (AU, VST3, Standalone, Unit Tests)
cmake --build build --config Release -j8

# Run automated tests
ctest --test-dir build --output-on-failure --verbose
```

### Installed Locations
After building, the plugin bundles are automatically copied to:
- **VST3**: `~/Library/Audio/Plug-Ins/VST3/Loop Bro.vst3`
- **Audio Unit (AU)**: `~/Library/Audio/Plug-Ins/Components/Loop Bro.component`
- **Standalone App**: `build/LoopBro_artefacts/Release/Standalone/Loop Bro.app`

### Validating Audio Unit
```bash
auval -v aufx LpBr LpBr
```

---

## How to Use

1. **Insert Loop Bro** (VST3/AU) on your guitar audio track, followed by **`LoopBroControl.amxd`**.
2. Set the track's **Monitor** to **Off**.
3. Click **ARM** in Loop Bro or `LoopBroControl.amxd`.
   - `LoopBroControl.amxd` automatically switches Monitor to **In** (Loop Bro mutes its output while armed/recording so you don't hear doubled guitar).
4. Adjust **Start Threshold** (amber line) and **Stop Threshold** (green line) using the **dB meter**.
5. Play your riff! Loop Bro detects the attack, switches to `RECORDING`, and shows elapsed time.
6. Stop playing. Once your guitar decays below `Stop Threshold` for `Stop Hold`:
   - Loop Bro saves the trimmed 24-bit WAV to `~/Music/LoopBro/Takes/` and auto-disarms.
   - `LoopBroControl.amxd` switches Monitor back to **Off**, inserts the clip into the next empty clip slot, applies your selected **Warp Mode** (default `Complex Pro`), updates Live's BPM if **Auto BPM** is `On`, enables looping, and immediately launches the clip.

---

## Ableton Live & Push 3 Integration 🎛️

Loop Bro includes deep, native integration for **Ableton Live 12+** and the **Ableton Push 3 controller** (in both Controller and Standalone modes) via its companion Max for Live audio device: **`LoopBroControl.amxd`** (with helper scripts **`loopbro_insert_clip.js`** and **`loopbro_meter.js`**).

```
┌────────────────────────────────────────────────────────────────────────┐
│ Ableton Audio Track                                                    │
│                                                                        │
│   Guitar In ──► [ Loop Bro (VST3/AU) ] ──► [ LoopBroControl.amxd ] ──► │
│                         ▲                          ▲                   │
│                         │   UDP 9001 (Control)     │                   │
│                         └──────────────────────────┤                   │
│                             UDP 9002 (Wave/State)  │                   │
│                                                    ▼                   │
│                                  [ LiveAPI: Clip Slots & Push 3 ]      │
└────────────────────────────────────────────────────────────────────────┘
```

---

### Ableton Push 3 Controller Support

`LoopBroControl.amxd` maps its controls across two Push 3 parameter banks (`live.banks`):

#### Bank 1: "Main" (Capture & Calibration)
| Push Encoder | Parameter Name | Hardware Short Name | Value Range / States | Description |
|:---:|:---|:---|:---|:---|
| **1** | **`Arm/Disarm`** | `Arm` | `Disarmed` / `Armed` | Arms the engine for auto-strum recording; turns to `STOP REC` during capture. |
| **2** | **`Input Level`** | `Input Lvl` | `-80.0 dB` to `0.0 dB` | Read-only live input level streamed from `/loopbro/meter` (updated via `set` to avoid Undo/automation). |
| **3** | **`Trigger Zone`** | `Trig Zone` | `\|`, `\|\|`, `\|\|\|`, `\|\|\|\|` | Read-only proximity to **Start Threshold**: `< -6 dB`, `-6..-3 dB`, `-3..0 dB`, `>= 0 dB`. |
| **4** | **`Start Threshold`** | `Start Thr` | `-80.0 dB` to `0.0 dB` | Input level that triggers automatic recording on first pick attack. |
| **5** | **`Release Zone`** | `Rel Zone` | `\|\|\|\|`, `\|\|\|`, `\|\|`, `\|` | Read-only proximity to **Stop Threshold**: `> +6 dB`, `+3..+6 dB`, `0..+3 dB`, `< 0 dB`. |
| **6** | **`Stop Threshold`** | `Stop Thr` | `-80.0 dB` to `0.0 dB` | Level below which signal must drop to initiate end of phrase. |
| **7** | **`Pre-Roll Time`** | `Pre-Roll` | `0 ms` to `2000 ms` | Audio prepended from the ring buffer to preserve the first transient. |
| **8** | **`Stop Hold Time`** | `Stop Hold` | `50 ms` to `10000 ms` | Duration amplitude must stay below Stop Threshold before finishing. |

#### Bank 2: "Clip" (Set-and-Forget Defaults)
| Push Encoder | Parameter Name | Hardware Short Name | Value Range / States | Description |
|:---:|:---|:---|:---|:---|
| **1** | **`Warp Mode`** | `Warp Mode` | `Beats`, `Tones`, `Texture`, `Re-Pitch`, `Complex`, `Complex Pro` | Warp mode applied to newly captured clips (default `Complex Pro`). |
| **2** | **`Auto BPM`** | `Auto BPM` | `Off` / `On` | When `On` (default), updates Live's tempo to match each new clip's auto-warped BPM. |
| **3–8** | *Unused* | `-` | — | Reserved. |

---

### Live Device GUI

1. **Live Input Metering & Zone Indicators**: Read-only `Input Lvl` dial (`-80.0` to `0.0 dB`) plus bar-only `Trig Zone` and `Rel Zone` proximity menus driven by `/loopbro/meter` via `loopbro_meter.js`.
2. **Last Captured Riff Waveform**: Displays the most recently captured guitar take loaded dynamically into a Max `buffer~` / `waveform~`.
3. **Track Audio Oscilloscope**: Real-time scrolling waveform monitor (`live.scope~`) tapping audio playing on the track.
4. **State Badge & Transport**: Colored status badge (`IDLE`, `ARMED`, `RECORDING`, `CAPTURED`) plus `ARM` and `SYNC` buttons.
5. **Warp Mode & Auto BPM Controls**: Select the warp mode for newly inserted clips and toggle automatic BPM matching directly from the bottom control row.

---

### Zero-Configuration OSC Bridge

The VST3/AU plugin and M4L device communicate over bidirectional local UDP sockets:
- **Port 9001 (M4L → Plugin)**: Transmits `/loopbro/arm`, parameter tweaks (`/loopbro/param/*`), and state resync queries (`/loopbro/query`).
- **Port 9002 (Plugin → M4L)**: Streams engine states (`/loopbro/state`), playhead/recording elapsed samples (`/loopbro/playhead`), dB peak metering (`/loopbro/meter`), and saved 24-bit take paths (`/loopbro/waveform/file`).
- **Headless Background Staging**: Takes are exported once to `~/Music/LoopBro/Takes/` and sent to M4L automatically even when the VST3/AU editor window is closed.
- **Instant SYNC**: Click `SYNC` in the M4L device (or send `/loopbro/query`) at any time to reconcile parameters and state.

---

### Building & Deploying the M4L Device

To regenerate the `.amxd` binary and deploy `LoopBroControl.amxd`, `loopbro_insert_clip.js`, and `loopbro_meter.js`:

```bash
python3 m4l/build_amxd.py
```

All three files are automatically copied to `~/Music/Ableton/User Library/Presets/Audio Effects/Max Audio Effect/`.
