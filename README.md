# SawDeck

A simple go-to supersaw synth (VST3), built on the Roland JP-8000 supersaw algorithm.

## How to get the VST3

1. Create a new GitHub repo called **SawDeck**.
2. Upload everything in this folder, including the hidden `.github` folder (it holds the build script).
3. Open the repo's **Actions** tab. The "Build SawDeck" run starts automatically and takes about 10 minutes.
4. When it's green, open the run and download **SawDeck-VST3-Windows**.
5. Unzip it and copy `SawDeck.vst3` into `C:\Program Files\Common Files\VST3`, then rescan plugins in REAPER.

## Skins
**Theme** (top right) switches between JP (SawDeck's own look), Midnight, Silver, Graphite and Simple, with brightness, accent colour, background tint and tint strength for each skin. The choice is shared with the other Ireground plugins.

## Controls

**SUPERSAW**
- **Saws** (1–16): how many stacked saws per note. 7 is the original JP-8000 layout.
- **Detune**: uses the JP-8000's own detune curve. It's gentle for most of the range and gets extreme in the last ~10%.
- **Mix**: uses the JP's mix curve. It turns the centre saw down while the detuned saws come up.
- **Spread**: stereo width of the saw stack.
- **Random Phase**: the saws start at random phases on every note (JP-style). Turn it off for a punchier transient that's the same on every note.
- **JP High-Pass**: the JP's high-pass filter that follows the note pitch. It cleans up the low end.

**PITCH**: Octave, Fine, Sub (a sine one octave down), Glide.

**FILTER**: the same engine as MultiFilter, on every voice.
- **Model:** Moog Ladder, Sallen-Key, State Variable, Acid (303-style diode ladder, squelchy) or Scream (MS-20-style, self-oscillating).
- **Mode** LP / BP / HP, **Slope** 6 / 12 / 24 dB.
- **Cutoff**, **Reso**, **Drive** (anti-aliased saturation going into the filter), **Env Amt** (±) and **Key Trk**. The filter has its own ADSR (FILTER ENV).
- Projects and presets made before this update keep their sound: State Variable at the same slope.

**NOISE**: a noise oscillator on every voice, mixed in before the filter, so it follows the filter and the amp envelope. Level, Width (0 % mono → 200 % extra wide), Colour (white, pink, brown) and Channels (stereo or mono).

**LFO**: one LFO with two targets (Cutoff, Resonance, Drive, Pitch, Noise level, Detune, Mix, Spread or Volume), each with its own ± amount. Shapes: sine, triangle, saw up/down, square, random steps, smooth random. *Synced* follows REAPER's tempo and locks to the song position. *Free* runs in Hz.

**OVERSAMPLING**: two settings, **Live** (while you play and work) and **Render** (when REAPER renders or freezes offline). Each can be Off, 2×, 4× or 8×. The whole synth (saws, noise, filters, drive) runs at that rate, then is filtered back down. Defaults are 2× live and 8× render. The display under VOICES shows the rate it's running at right now. "Online render" in REAPER's render dialog counts as live.

Measured at 44.1 kHz, oscillator alias tones on a 2.6 kHz saw sit at −30 dB with oversampling off, −69 dB at 4× and −90 dB at 8×. Rough CPU for an 8-note chord with 7 saws, noise and the Acid filter, on one core of a modest machine: about 6 % off, 12 % at 2×, 24 % at 4×, 47 % at 8×.

**AMP ENV**: ADSR plus Velocity sensitivity.

**VOICE / OUTPUT**: Voices (polyphony 1–16; 1 = mono legato), Bend range, Volume, output meter.

Double-click any control to reset it. Mouse wheel nudges controls. The window is resizable and remembers its size.

## Presets

There are 16 factory presets in the dropdown. **SAVE** writes your own presets to `Documents\SawDeck Presets`, and they then show up in the dropdown under USER.
