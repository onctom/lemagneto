# LeMagneto User Manual

*4 Track Stereo Home Studio — oncTom*

LeMagneto turns your computer into a compact four-track home studio with the feel of a vintage cassette recorder.
This manual covers every control, workflow and shortcut.

---

## 1. The control surface at a glance

The window has a fixed 16:9 layout (1344 × 756 logical pixels) that scales with the window size. From top to bottom:

1. **Header** — product name and tagline, the **project plaque**, and the action buttons **NEW**, **OPEN**,
   **SAVE**, **EXPORT WAV**, **PLUG-INS**, **SETTINGS**.
2. **VU meter row** — four analogue-style meters (one per track) fed by the post-fader track levels.
3. **Mixer** — four track strips (**CH 1–CH 4**) and the **MASTER** strip.
4. **Cassette bay** — mechanical-style bar/beat counter, a four-lane tape display, and six transport keys
   (**REC**, **PLAY**, **REW**, **FF**, **STOP**, **PAUSE**). The printed **PITCH** knob is decorative skin artwork,
   not an active control.
5. **Footer** — status LED and message, transient alerts, audio/MIDI device line, master LED ladder and the
   **oncTom** logo.

### Window size

LeMagneto keeps a fixed 16:9 aspect ratio. Resize the window between 750 × 450 and 2700 × 1620; on launch it fits
itself to your primary display. Everything scales uniformly, including text and controls.

---

## 2. Header and project management

### Project plaque

The centre plaque shows:

- **PROJECT name** in large capitals,
- the **folder name and path** when the project has a folder, or
  `UNSAVED · PRESS SAVE TO CREATE A PROJECT FOLDER`,
- a status lamp: green **SAVED** or red **MODIFIED** (unsaved changes or no folder yet).

The project name updates live as you change it in the project dialogs.

### NEW

Opens the **NEW PROJECT** dialog:

- **Project name** (defaults to the current name or `My Project`),
- **parent folder** (defaults to `LeMagneto Projects` in your Documents folder).

LeMagneto creates a folder named after the project inside the parent folder and prepares a fresh
`<Project Name>.lmag` session in it. If the current session has unsaved work with recorded content, you are asked
to confirm before discarding it. Press **SAVE** afterwards to write the new project file.

### OPEN

Opens a file chooser filtered to `*.lmag`. Double-click a project file to load it. Loading stops any transport,
closes plug-in editor windows, restores every control from the project (tracks, master, click switch, tempo,
inserts and plug-in states) and reports missing/offline plug-ins in a dialog and the footer.

### SAVE

- If the project already has a folder, **SAVE** (or `Ctrl/Cmd + S`) writes the `.lmag` file immediately and clears
  the **MODIFIED** lamp.
- If the session is unsaved, a **SAVE PROJECT** dialog asks for the name and parent folder, creates the folder and
  writes the project file.

A project file stores: project name, tempo, click on/off, master trim, master gain, all four track settings
(mode, input routing, arm, mute, gain, trim, pan, high/low EQ, MIDI channel), the recorded audio and MIDI clips,
and the full plug-in chain of all 20 insert slots (plug-in identity, bypass state and plug-in state).

### Settings

**SETTINGS** opens the **AUDIO & MIDI SETTINGS** window:

- **Audio device selector** — output/input interface, sample rate, buffer size, active input channels.
- **Live routing summary** — tells you whether your interface exposes 1 or 2+ inputs and which input routings are
  therefore available.
- **MIDI inputs** — enable/disable connected MIDI devices for MIDI tracks.
- **RESCAN PLUG-INS** — rescans the standard plug-in folders.

Settings are saved automatically to `LeMagneto/LeMagneto.settings` in the platform application-data folder
(`~/.config`, `~/Library/Application Support`, `%APPDATA%`).

### EXPORT WAV

Renders the four-track stereo mix to a **24-bit stereo WAV** file:

- Opens a save dialog suggesting `<Project Name>.wav` (in the project folder, or your Music folder for unsaved
  sessions). `.wav` is appended automatically if omitted.
- The export runs offline (faster than real time) and shows an amber progress bar in the footer.
- Signal path: every track's recorded audio/MIDI clip is played through its EQ, pan, fader and inserts; the summed
  stereo mix then passes through the **master trim**, the **master inserts**, and the **master fader**.
- **BOUNCE** routing is a recording feature only. During export, a bounce track behaves like a normal recorded
  track (its clip is mixed through its own strip).
- When finished, the footer shows the full path, duration and format.

If the session contains nothing to export, LeMagneto tells you and stops.

### PLUG-INS

Opens the **PLUG-IN PATCHBAY · LeMagneto** window targeting the first insert slot. See section 6.

---

## 3. Track strips (CH 1 – CH 4)

Each channel strip is laid out identically. Every knob and switch has a white caption on a dark plate under it
that also shows the current value. Right-click anywhere on a strip (or on one of its controls) to open its options
menu.

| Control | What it does |
| ------- | ------------ |
| **INPUT** | Input routing selector (**Audio** tracks only). Click the knob to pick from a popup list, or use the mouse wheel to cycle: `IN 1`, `IN 2`, `1+2`, `BOUNCE`. `IN 2` and `1+2` require a two-input audio interface; a notice appears in the footer if they are unavailable. |
| **GAIN** | Input trim, −20 dB to +20 dB. Drag up/down; hold **Shift** for fine adjustment; double-click resets to 0 dB; mouse wheel also adjusts. |
| **HIGH** | High shelving EQ, −12 dB to +12 dB. Drag, Shift-drag, wheel; double-click resets to 0 dB. |
| **LOW** | Low shelving EQ, −12 dB to +12 dB. Same gestures as HIGH. |
| **PAN** | Stereo pan, `L 100` … `C` … `R 100`. |
| **ARM** (red switch) | Arms (`REC ARM`) the track for recording. The rocker lights red when armed and a red dot appears in the strip header. |
| **MUTE** (dark switch) | Mutes the track output and lights amber. Muted tracks still record but are not heard in the mix or bounce. |
| **MODE** | Toggle between `AUDIO` and `MIDI`. MIDI mode lights the actuator blue. |
| **FADER** | Track level, −60 dB to +10 dB with a tapered scale. Drag the cap; mouse wheel moves in small steps (Shift = finer); double-click resets to 0 dB. The caption shows the level in dB. |
| **INS n/4** | Insert pill in the strip header. The LED is green when at least one plug-in is loaded. Click it to open the patchbay on the first empty insert (or insert 1). |

The strip header also displays the channel number, the armed indicator and the insert count `n/4`
(four inserts per track).

### Input routing details

- **IN 1** — records the audio interface's input 1 to both sides of the track.
- **IN 2** — records input 2 (needs a two-input interface).
- **1+2** — records inputs 1 and 2 as a stereo pair (needs a two-input interface).
- **BOUNCE** — records the **actual playing audio mix** back onto this track ("bounce down"):
  - While armed and recording, the other playing tracks (non-bounce, non-muted) are summed through their strips
    into a temporary stereo mix. This mix is copied into the bounce track as its input.
  - The bounce track then runs its own inserts, EQ, pan, fader and meters on that captured mix before it is
    recorded — so you can print effects and EQ onto the bounced take.
  - The bounce track's live output is omitted from the master while it is capturing, so the mix is **not doubled**.
  - When the transport is stopped, an unarmed bounce track is silent. MIDI tracks ignore bounce routing; switch a
    track to `MIDI` mode to record MIDI instead.
  - During offline WAV export, bounce tracks are treated as ordinary recorded clips (see *EXPORT WAV*).

### Audio vs MIDI tracks

- **AUDIO** tracks record the selected audio input.
- **MIDI** tracks record incoming MIDI from the chosen MIDI input and MIDI channel (see *MIDI channel* below) and
  play that MIDI through instruments loaded in the track's inserts. The default MIDI channel is **OMNI** (all
  channels); choose channel 1–16 from the strip's right-click menu. Audio input routing is disabled in MIDI mode.
- Both kinds of take appear on the tape display, play through EQ/pan/fader/inserts, and are included in the WAV
  export.

---

## 4. Recording, transport and the tape display

### Transport keys

The six keys below the cassette bay mirror the printed legends on the skin:

| Key | Action |
| --- | ------ |
| **REC** (also `R`) | Starts a recording pass: a **two-bar count-in** (8 clicks at the current tempo) precedes recording of the armed tracks. While rolling or counting in, pressing **REC** again stops and finalises the take. If no track is armed, the footer shows an error and nothing is recorded. |
| **PLAY** | Starts playback from the current tape position. While playing, it pauses in place (keeps the tape position) — same as **PAUSE**. |
| **REW** (also `Left`) | Seeks 2 seconds backwards (stopped/paused/playing; not during a recording pass). |
| **FF** (also `Right`) | Seeks 2 seconds forwards. |
| **STOP** | Stops playback, or stops and finalises the current recording/count-in. Leaves the playhead where it stopped. |
| **PAUSE** (also `Space`) | Starts playback when stopped; pauses in place while playing. During a recording pass it asks you to stop the recording first. |

Paused and playing states are shown by key lamps, the tape display's status pill, and the transport mode colour.
The **PAUSE** key lamp is lit while paused; **STOP** is lit while stopped and not paused; **REC** is lit red during
count-in/recording; **PLAY** is lit green while playing.

### Two-bar count-in

- Every recording pass starts with two bars of 4/4 at the session **TEMPO** (8 beats).
- The **CLICK** switch on the master strip enables or disables the audible metronome click. Even with the click
  muted, the two-bar pre-roll still runs silently so you have the same lead-in time.
- The bar/beat counter and tape display show the count-in state; the footer alert says
  `COUNT-IN · 2 BARS · GET READY`.
- `Space` / **PLAY** is ignored during count-in or recording; stop first.

### Finalising a take

When recording stops, LeMagneto creates a new clip from the start of the pass to the stop point (audio for AUDIO
tracks, MIDI notes with automatic note-offs for MIDI tracks). A new take on a track replaces that track's previous
take (four-track workflow: one take per track), and the project becomes **MODIFIED**.

### Tape display

The green VFD panel in the cassette bay shows:

- large **timecode** `MM:SS.cc`,
- a status pill (`STOPPED`, `PLAYING`, `COUNT-IN`, `RECORDING`),
- `BAR nnn · BEAT n` (during count-in it shows the count-in bar/beat),
- the session tempo and `4/4` meter,
- four colour-coded lanes (one per track): **AUD** for audio clips, **MID** for MIDI clips, **BNC** for a track
  using bounce routing, a waveform or MIDI-note overview, an amber playhead, and a red record dot on armed tracks.

**Click or drag** anywhere in the display to park the playhead at that time. **Right-click** opens the master
options menu.

### Keyboard shortcuts

| Shortcut | Action |
| -------- | ------ |
| `Space` | Play / pause (keeps position) |
| `R` | Record (starts count-in or stops and finalises) |
| `P` | Play / pause (alternative key) |
| `Home` | Return to zero |
| `Left` / `Right` | Rewind / fast-forward 2 seconds |
| `Ctrl/Cmd + S` | Save project |
| `Ctrl/Cmd + O` | Open project |
| `Ctrl/Cmd + N` | New project |
| `Ctrl/Cmd + E` | Export WAV |

Shortcuts are ignored while a dialog has keyboard focus.

---

## 5. Master strip

| Control | What it does |
| ------- | ------------ |
| **TEMPO** | Session tempo from 40 to 240 BPM in 0.5 BPM steps (drag, Shift-drag, wheel; double-click resets to 120 BPM). Drives the count-in click and is sent to hosted plug-ins as host tempo / transport. |
| **CLICK** | Turns the count-in click sound on/off (default on). Does not change the two-bar pre-roll length. |
| **TRIM** | Master trim, −20 dB to +12 dB (linear gain 0 to 4×, default 0 dB). Applied to the mix **before** the master inserts; also affects bounce capture. |
| **MASTER** fader | Master output level, −60 dB to +10 dB, double-click resets to 0 dB. |
| **LED ladder** (footer) | Two-row (L/R) eight-segment master level ladder with green/amber/red LEDs; caption `MASTER`. |
| **Master inserts** | Four insert slots, managed from the patchbay or the master right-click menu (see below). |

---

## 6. Plug-in patchbay and insert slots

LeMagneto hosts **VST3** plug-ins on Linux, Windows and macOS, plus **Audio Unit (AU)** on macOS. There are
**20 slots** in total:

- 4 inserts × 4 tracks = slots for `TRACK 1 … TRACK 4 · INSERT 1 … 4`
- 4 inserts for `MASTER · INSERT 1 … 4`

Each insert is a serial position in its strip's chain: the track signal flows through insert 1 → 2 → 3 → 4 after
the EQ and before the fader/pan (master inserts sit between master trim and master fader). If a slot is bypassed,
the signal passes through unprocessed.

### Opening the patchbay

- Click a strip's **INS n/4** pill, or the header **PLUG-INS** button.
- Use **OPEN PLUG-IN RACK…** in a track or master right-click menu.
- Choose **LOAD / CHANGE…** on a specific slot in the right-click **INSERTS** submenu (targets that exact slot).
- The patchbay has a **slot selector** for all 20 locations; changing the target slot while the window is open
  retargets the patchbay.

### Patchbay actions

- **Scan** standard plug-in folders automatically on first launch and on demand with **RESCAN PLUG-INS** in
  Settings; scanning progress is shown in the footer/alert line.
- **Load** a plug-in from the scanned list into the currently targeted slot (effects and instruments).
- **Edit / open editor** for a loaded plug-in; the editor opens in its own vintage-framed window. Each slot has at
  most one editor window; clicking **Edit** again brings the existing window to front.
- **Bypass / unbypass** and **Remove** a loaded plug-in.
- Loaded plug-ins report their name, format (`VST3`, `AU`) and online/offline state. Offline plug-ins keep their
  slot and stored state but pass audio through unchanged and can be reloaded or removed.

Plug-in editors are closed automatically when their plug-in is removed or replaced, and when a project is
loaded or a new project is created.

### Transport and tempo sync

Hosted plug-ins receive the host transport: play/stop state, song position in samples and quarter-notes, bar/beat
position, tempo (BPM) and time signature (4/4), so tempo-synced delays, LFOs, tremolos, sequencers and arpeggiators
follow the session tempo and the tape position (including count-in lead-in). Plug-ins run both during playback and
while recording, and their audio is included in bounce captures (for track inserts) and in the WAV export.

---

## 7. Right-click menus

Every strip and the master strip expose their full feature set through right-click popup menus.

### Track menu (right-click anywhere on CH 1–4)

- **MODE** → `AUDIO` / `MIDI`
- **MIDI CHANNEL** → `OMNI (ALL CHANNELS)` or channels 1–16 (enabled in MIDI mode)
- **INPUT ROUTING** → `IN 1`, `IN 2`, `IN 1+2 STEREO`, `BOUNCE - RECORDS THE PLAYING MIX` (enabled in Audio mode;
  unavailable options are greyed out and explain that a 2-input interface is needed)
- **ARM TRACK / DISARM TRACK**
- **MUTE TRACK** (ticked when muted)
- **INSERTS** → submenu for insert 1–4 showing plug-in name/state, with **LOAD / CHANGE…**, **OPEN EDITOR**,
  **BYPASS / UNBYPASS**, **REMOVE**
- **OPEN PLUG-IN RACK…** (opens the patchbay on the first empty track insert)
- **CLEAR TRACK…** (enabled when the track has a take; erases the take after confirmation)

### Master menu (right-click on the master strip, tape display, tempo/click/trim/fader, or transport keys)

- **MASTER INSERTS** → submenu for insert 1–4 with **LOAD / CHANGE…**, **OPEN EDITOR**,
  **BYPASS / UNBYPASS**, **REMOVE**
- **OPEN PLUG-IN RACK…**
- **TEMPO** → presets (70, 80, 90, 100, 110, 120, 128, 140, 160, 180 BPM), plus **TEMPO DOWN 1 BPM** and
  **TEMPO UP 1 BPM**
- **COUNT-IN CLICK** (ticked when enabled)
- **RESET TRIM TO 0 dB**
- **CLEAR ALL TRACKS…** (enabled when the session has content; erases all four takes after confirmation)

### Clearing tracks

- **CLEAR TRACK…** asks for confirmation, then erases the recorded take on that track.
- **CLEAR ALL TRACKS…** asks for confirmation, then erases all four takes.
- Clearing is not allowed while counting in or recording; stop the pass first. Cleared takes cannot be restored, so
  save a copy of your project first if in doubt. Tracks that are already empty simply report that in the footer.

---

## 8. Meters, read-outs and footer

- **VU meters (1–4)** — vintage-style moving-needle meters showing each track's post-fader level from −20 to +3;
  they respond smoothly to peaks. In the headless preview they are driven by `setPreviewMeters`.
- **Master LED ladder** — two rows of 8 LEDs (L and R) in the footer, green up to mid-level, amber for loud, red
  for peaks.
- **Counter** — three-digit bar/beat counter styled like a mechanical tape counter (with a small column of status
  LEDs). It counts bars and beats at the session tempo, shows count-in bars/beats during pre-roll, and displays the
  preview value in the off-screen renderer.
- **Footer line 1** — green status lamp + the latest status message (red for errors). During scan, export or
  another long operation the right side shows progress (e.g. `EXPORTING 42%`) or a status tag.
- **Footer line 2** — transient alert message (amber, red for errors), or the default keyboard/right-click hint when
  no alert is active.
- **Footer line 3** — audio device description, MIDI status, sample rate, input count, and reminders:
  `24-BIT WAV EXPORT · 2-BAR COUNT-IN`.
- **Footer bottom-right** — the oncTom logo (pasted on the background in the bottom-right corner).

---

## 9. Workflow examples

### Record a four-track song

1. **SETTINGS**: select your interface and confirm at least 2 inputs (needed for `IN 2` / `1+2`).
2. **CH 1**: `INPUT = IN 1`, **ARM** on. Press **REC**. After 8 count-in clicks, play/record your first part.
   Press **STOP** (or **REC**) to finalise.
3. **CH 2**: `INPUT = IN 2` (or `1+2` for stereo), **ARM** on. Press **REC**; monitor CH 1 while recording.
4. Repeat for **CH 3** if desired, or use **CH 3** with `INPUT = BOUNCE` to print a submix of earlier tracks.
5. Use **CH 4** in `MIDI` mode with an instrument loaded in its insert to add a MIDI part.
6. **SAVE**, then **EXPORT WAV** to render the 24-bit stereo mix.

### Bounce / ping-pong recording

1. Set up your playing tracks with their inserts and levels; do not mute them.
2. On an empty track choose **INPUT = BOUNCE** and press **ARM**.
3. Press **REC**. During count-in and recording, the other tracks are summed into the bounce track, processed by
   the bounce track's own EQ/inserts/fader and recorded. The bounce track is not doubled into the master.
4. Stop and finalise. The bounce track now holds a printed stereo take you can play back normally and mute the
   source tracks to compare.

### Add tempo-synced effects

1. Set **TEMPO** on the master strip (drag, wheel, double-click to reset to 120 BPM, or use the master
   right-click menu presets).
2. Click **INS n/4** on a track and load a delay/tremolo/LFO VST3 (or AU on macOS).
3. Play back: the plug-in follows transport and tempo. Add the instrument to the track in **MIDI** mode.

---

## 10. Files and compatibility

- **Project files**: `<Project Name>.lmag` inside a folder of the same name. Default parent: `LeMagneto Projects`
  in Documents. `.lmag` stores all engine settings, clips, master settings and plug-in states.
- **Exported audio**: 24-bit PCM stereo WAV at the current engine sample rate (project mixdown).
- **Settings file**: `LeMagneto/LeMagneto.settings` in the platform application-data folder.
- **Plug-in formats**: VST3 on Linux/Windows/macOS; AU additionally on macOS.
- **Platforms**: Linux (ALSA/JACK), macOS 11+ (universal arm64 + x86_64), Windows 10/11 x64. See
  [BUILDING.md](BUILDING.md) for build instructions.
