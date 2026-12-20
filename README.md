# Loop Bro

![Release](https://img.shields.io/github/v/release/delta-orchid/loop-bro?style=flat-square&color=f59e0b)
![Platform](https://img.shields.io/badge/platform-macOS%2012%2B-000000?style=flat-square&logo=apple)
![Formats](https://img.shields.io/badge/formats-VST3%20%7C%20AU%20%7C%20Standalone-2563eb?style=flat-square)
![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?style=flat-square&logo=cplusplus)
![JUCE 8](https://img.shields.io/badge/JUCE-8-84cc16?style=flat-square)
![Ableton Live](https://img.shields.io/badge/Ableton%20Live-12%2B-111827?style=flat-square&logo=abletonlive)
![Push 3](https://img.shields.io/badge/Push%203-Native%20Banks-10b981?style=flat-square)

### Stop Tap-Dancing. Start Playing.

**The hands-free, auto-triggered audio looper built for live loopers—guitarists, vocalists, synth players, bassists, and multi-instrumentalists.**

Available as **VST3**, **AU**, and **macOS Standalone**, Loop Bro turns your computer and **Ableton Live** into an effortless looping rig. Arm it, play your phrase, and let Loop Bro catch the very first transient, trim the tail cleanly, and drop a warped, looping 24-bit clip straight into Ableton Live's next empty Session View slot—ready to launch, layer, process, and arrange.

---

## Why Loop Bro Over a Hardware Looper?

Hardware looper pedals make you split your brain between **playing music** and **doing footwork**. One slightly late stomp clips your downbeat. One early stomp cuts off your reverb tail. And when inspiration strikes, your best idea is trapped inside a tiny pedal buffer with limited memory, clunky exports, and zero DAW integration.

**Loop Bro replaces the stompbox with your DAW—no extra boxes, no extra cables, no tap-dancing.**

| | Hardware Looper Pedal | **Loop Bro + Ableton Live** |
|:---|:---|:---|
| **Triggering** | Manual footswitch stomp (requires precise foot dexterity) | **Hands-free auto-trigger** on attack transient |
| **Start of the Loop** | Easy to clip the first note or chord | **Configurable `0–2000 ms` pre-roll buffer** + 3 ms cosine fade-in |
| **End of the Loop** | Manual double-tap / stop timing | **Auto tail-trimming** on decay + 15 ms anti-click fade-out |
| **Dexterity Required** | High—hard to nail while singing, playing keys, or standing awkwardly | **Zero**—just play and stop when the phrase ends |
| **Clip Storage & Recall** | Limited onboard slots, tedious menu diving | **Unlimited 24-bit WAV takes** saved to `~/Music/LoopBro/Takes/` |
| **Live Integration** | Trapped in one box; must re-record into your DAW | **Auto-inserts into Session View**, warps, sets BPM, loops & launches |
| **Creative Power** | Fixed pedal FX and basic overdubs | **All of Ableton Live**: racks, sends, mixing, scenes, automation, Arrangement View & Push 3 |
| **Space, Cables & Cost** | Takes up floor/desk space, power supply & patch cables (\$150–\$500+) | **Zero extra hardware**, zero cables, zero clutter |

---

## Built for Real-World Live Looping

- **Hands-Free Auto-Capture**: Whether your hands are on a fretboard, keyboard, mic, or horn, Loop Bro continuously monitors your input with a fast-attack envelope follower and starts recording the instant you cross `Start Threshold`.
- **Perfect Downbeats Without Footwork**: The configurable **Pre-Roll Ring Buffer (`0–2000 ms`)** captures audio *before* the trigger fires, with a smooth 3 ms raised-cosine fade-in—so you never miss a pick attack, breath, or slide-in.
- **Seamless Endings, Every Time**: When your phrase decays below `Stop Threshold` for `Stop Hold ms`, Loop Bro stops, trims trailing silence automatically, and applies a 15 ms cosine fade-out so loops end cleanly with zero clicks.
- **Full Ableton Live Power**: Instead of being locked inside a standalone looper, every take lands directly in Ableton Live's next empty clip slot (creating new scenes automatically). Stack tracks, add FX chains, resample, rearrange in Arrangement View, or perform with scenes.
- **Instant Warp Mode & Auto BPM**: Pick any Ableton Live warp mode (`Beats`, `Tones`, `Texture`, `Re-Pitch`, `Complex`, `Complex Pro`, default **`Complex Pro`**) and keep **Auto BPM** **`On`** so Live's project tempo automatically locks to your captured phrase.
- **Monitor-Off Workflow (No Doubled Audio)**: `LoopBroControl.amxd` automatically switches the track's Monitor to `In` while Armed/Recording (with Loop Bro's output muted) and back to `Off` once captured—so your live loops play cleanly alongside your performance.
- **Early Stop & Clean Re-Arm**: Disarm or hit `STOP REC` mid-take to finalize cleanly on demand. Re-arming dynamically resets envelope followers and buffers so lingering decay tails never trigger false captures.
- **Zero Extra Footprint**: Keep your rig light—no bulky pedalboard additions, no extra wall warts, no noisy patch cables.

---

## Technical Highlights

- **Minimal Capture-Only UI**: Streamlined interface focused on `ARM`, live dB level metering with threshold markers (Amber Start / Green Stop), waveform preview / drag-to-DAW, and 4 precision detection controls.
- **Native Push 3 Integration**: Full two-bank parameter mapping with live, read-only input metering and bar-only trigger/release zone indicators (`|`, `||`, `|||`, `||||`).
- **C++20 & JUCE 8**: Fast, reliable, low-latency engine built as **VST3**, **AU**, and **macOS Standalone**.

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
