# chano 1 Channel Strip — Build Plan

*Plugin name: **chano 1**, by **Xena Labs** (manufacturer code `Xena`, plugin code `Chn1`). "PG-18" was the working title.*

*Revision 3 · 2026-12-13 · reflects the approved UI (design board 51, "chano 1 · refined"). Rev 3: the saturation row's HEAD BUMP is replaced by its own LOW CUT / HIGH CUT.*

A VST3 (+ AU, + CLAP if cheap) channel strip:
**Low/High Cut → EQ → Compressor → Saturation → Tape Limiter**. Every control is a **stepped
rotary switch**, styled after Soviet-era industrial control panels. The compressor and
saturation are voiced after PSP VintageWarmer's "few controls, musical curves" philosophy. This
is *inspired by* Warmer, not a clone: no PSP names, graphics or presets.

Related docs:
- **`docs/UI.md`**: the full visual and interaction spec for the approved design.
- **`docs/RESEARCH.md`**: the open-source survey (GitHub repos, licenses, code-level findings)
  and the "what makes it musical" notes.
- Design canvas (all rounds, final = board 51): https://claude.ai/artifact/DZ1YUqvZdKZvajDU6XDjdG

---

## 1. Design principles

1. **Stepped, repeatable, hard to make sound bad.** Each control has 4–6 engraved positions,
   chosen so that every position is a useful setting. Recall is exact: "Drive +6, Knee Tape,
   Speed III". This is the Warmer lesson: coupled, curve-shaped controls, not every parameter.
2. **Harmonics come from character, not knobs.** Users pick Clean / Tape / Tube / Iron, and each
   profile sets its own harmonic recipe. There are no Odd/Even controls.
3. **The output protects itself.** The last stage is a tape-style soft clipper. Peaks bend
   musically below a ceiling, an amber lamp shows when it's working, and a red lamp shows a real
   over.
4. **One meter, three views.** A single needle switches between Input, GR and Output.
5. **Internal voicing over exposed options.** Filter slopes, stereo link, feed-forward/feedback
   blend, EQ frequencies and auto-gain are fixed by voicing, not shown in the UI (see §3.2).

## 2. What we take from PSP VintageWarmer

| Warmer idea | How chano 1 uses it |
|---|---|
| **Drive** into the dynamics, with no threshold knob | `DRIVE` (0 … +12 dB) pushes into a fixed internal threshold; output is auto-compensated |
| **Knee**: one control from hard limiting, through a tape-like curve, to soft compression | `KNEE` Hard / Firm / Tape / Soft, each setting both knee width and ratio |
| **Speed**: attack and release coupled, named after tape speed | `SPEED` I–V: five voiced attack/release pairs |
| **Release** as a multiplier, plus Auto | `RELEASE` ¼ · ½ · 1 · 2 · 4 · **AUTO** (program-dependent) |
| **Ceiling**, a hard-knee output limit | Replaced by the **Tape Limiter**: Ceiling + Softness on a tape-shaped soft clip |
| **FAT** double-sampling | `OVERSAMPLE` 1× / 2× / 4× / 8× around the nonlinear stages |
| VU/PPM meters, overload lights | One switchable dial (Input / GR / Output) + TAPE and CLIP lamps |

---

## 3. Signal flow and parameters

```
In ─► LOW CUT ─► HIGH CUT ─► EQ (4 bands) ─► COMPRESSOR ──(comp MIX)──┬──────────────────────────────────────────┐
                                                  ▲                    │                                          │ dry
                       detector: SC FILTER ───────┘                    └► sat LOW CUT ► SATURATION* ► sat HIGH CUT* ┴(sat MIX)► TAPE LIMITER* ► OUTPUT ► Out
                                                                                      └──── * runs inside the oversampled block ────┘
```

- The dry paths for both MIX controls are latency-aligned.
- The saturation row's LOW CUT / HIGH CUT filter **only the wet (saturated) path**. The dry signal
  stays full-range, so you choose which band gets the harmonics without thinning the mix.
- Global BYPASS crossfades over 10 ms and is latency-compensated.
- The fixed order (EQ before compressor, high cut before saturation) is a deliberate
  simplification for v1. Pre/post switches are out of scope.

### 3.1 User controls (exactly what's on the panel)

All switches are host-automatable **choice parameters**. Every position change is smoothed
(20–50 ms ramps or crossfades) so stepping never clicks.

**FILTER · EQ** row

| Control | Positions | DSP meaning |
|---|---|---|
| LOW CUT | **continuous**: OFF, then 20 Hz … 500 Hz | 18 dB/oct high-pass with a small bump at the corner |
| HIGH CUT | **continuous**: OFF, then 20 kHz … 2 kHz | 12 dB/oct low-pass |
| LOW | **continuous** −15 … +15 dB | Baxandall shelf @ 100 Hz |
| LOW MID | **continuous** −15 … +15 dB | bell @ 400 Hz, proportional Q |
| HIGH MID | **continuous** −15 … +15 dB | bell @ 2.5 kHz, proportional Q |
| HIGH | **continuous** −15 … +15 dB | Baxandall shelf @ 10 kHz |

**COMPRESSOR** row

| Control | Positions | DSP meaning |
|---|---|---|
| DRIVE | 0 · +3 · +6 · +9 · +12 dB | gain into detector and gain stage; threshold fixed at −18 dBFS internally; auto make-up |
| KNEE | HARD · FIRM · TAPE · SOFT | (width, ratio) = (0 dB, ∞) · (6 dB, 8:1) · (15 dB, ~4:1 rising) · (30 dB, ~2:1) |
| SPEED | I · II · III · IV · V | attack / release ≈ 0.3/40 · 1/80 · 3/150 · 10/300 · 30/600 ms |
| RELEASE | ¼ · ½ · 1 · 2 · 4 · AUTO | multiplies SPEED's release; AUTO = program-dependent dual path with opto memory |
| SC FILTER | OFF · 60 · 90 · 150 Hz | 6 dB/oct HPF on the detector only |
| MIX | 25 · 50 · 75 · 100 % | parallel compression (dry = post-EQ) |

**SATURATION** row

| Control | Positions | DSP meaning |
|---|---|---|
| CHARACTER | CLEAN · TAPE · TUBE · IRON | selects the harmonic profile (§4.4); CLEAN bypasses the shaper |
| HEAT | 0 · 25 · 50 · 75 · 100 | drive into the profile (≈ 0 … +18 dB), Density-style gentle low end |
| LOW CUT | OFF · 60 · 120 · 250 · 500 Hz | 12 dB/oct HPF **before** the shaper, wet path only: lows bypass the saturation and stay clean and tight |
| HIGH CUT | OFF · 12k · 8k · 5k · 3k | 12 dB/oct LPF **after** the shaper, wet path only, at the oversampled rate: tames fizz from the new harmonics |
| OVERSAMPLE | 1× · 2× · 4× · 8× | oversampling factor for saturation + limiter (default 2×) |
| MIX | 0 · 25 · 50 · 75 · 100 % | dry/wet of the saturation stage only |

**Right panel**

| Control | Positions | DSP meaning |
|---|---|---|
| METER | INPUT · GR · OUTPUT | pushbutton group; meter source (UI-only, saved with state) |
| CEILING | 0 · −0.3 · −1 · −3 dBFS | where the tape curve flattens |
| SOFTNESS | HARD · ½ · TAPE · SOFT | knee width below the ceiling ≈ 0 · 3 · 6 · 10 dB |
| OUTPUT | −6 · −3 · 0 · +3 · +6 dB | final trim, after the limiter |
| BYPASS | on/off | global, 10 ms crossfade |
| TAPE lamp | — | amber: the limiter is shaping by > 0.1 dB (held 300 ms) |
| CLIP lamp | — | red: pre-limiter level > ceiling + 1 dB, or a true-peak over (held 2 s, click to reset) |
| POWER lamp | — | decorative; dims when bypassed |

### 3.2 Internal voicing (fixed, not on the panel)

| Item | Value | Note |
|---|---|---|
| Low/high cut slopes | 18 / 12 dB/oct | console practice (SSL-style) |
| Saturation cut slopes | 12 / 12 dB/oct | gentle; wet path only |
| Tape head bump | +1 dB @ ~70 Hz, Q ≈ 1.2 | built into the TAPE profile (no longer a user control) |
| EQ band frequencies | 100 Hz · 400 Hz · 2.5 kHz · 10 kHz | to be confirmed by ear in Milestone 7 |
| Proportional Q | always on | Q 0.7 at 0 dB → 1.6 at ±3 dB → 2.0 at ±15 dB |
| Stereo link | 70 % max / 30 % mean | diode-bridge-like |
| FF ↔ FB blend | ~30 % feedback | smoother, self-correcting |
| Compressor "color" | ~5 % | a little fast-GR distortion at SPEED I–II |
| Auto gain | on | drive and heat are level-compensated analytically |
| Stepped-value smoothing | 30 ms | gains ramp in dB; filter cutoffs glide in log-frequency |

Any of these can later move into an "advanced" drawer if users ask. None of them are in v1.

---

## 4. DSP design notes

### 4.1 Low / high cut
- Cascaded Butterworth sections; the fixed corner bump is applied to the last 2-pole section of
  the low cut only.
- Analog-matched coefficients (Vicanek, or Ivantsov 2025; see RESEARCH §7), run in a **TPT SVF**
  so stepping between positions glides instead of clicking.
- The SC FILTER reuses the same class (1-pole, 6 dB/oct).

### 4.2 EQ
- TPT/SVF topology, analog-matched bells and Baxandall shelves, so curves match the analog
  prototype up to 20 kHz.
- Fixed frequencies and proportional Q (§3.2). The ±3 dB range is deliberately gentle: this is
  a tone-shaping strip, not a surgical EQ.
- Coefficients are recomputed per sample only while a step change is ramping.

### 4.3 Compressor
- Feed-forward log-domain gain computer (Giannoulis/Massberg/Reiss 2012), blended ~30 % toward
  feedback using the feedback gain-computer form `(ratio − 1)/(2·knee)` so the ratio stays
  consistent (chowdsp).
- Order: gain computer → **GR ballistics in dB** (CTAGDRC). Branching peak detector, release ≥ 2×
  attack enforced internally.
- **KNEE** positions set (width, ratio) per §3.1. TAPE lets the ratio rise with GR, like a very
  soft hardware knee.
- **SPEED** I–V sets the attack/release pair; **RELEASE** multiplies it.
- **RELEASE = AUTO**:
  - Fast peak path plus slow RMS path, mixed by crest factor (TDR Kotelnikov / CTAGDRC style).
  - Opto memory: the slow-path weight grows with integrated GR, plus GR-dependent time
    constants `R = 480/(3 + GR_dB)` (Squeezer's model).
- GR is **C¹-continuous** with **release hold** (lamb-rs ideas), which gives a smooth, musical
  GR trace.
- **SC FILTER** acts on the detector only. **MIX** is a latency-aligned parallel blend.

### 4.4 Saturation (character profiles)
Shared engine:
- Runs inside the oversampler, with first-order **ADAA in "MinusX" mode** (anti-alias `f(x) − x`,
  add `x` back) so low HEAT stays transparent. Report its 1-sample latency.
- Two gentle stages (emphasis filter → shaper → de-emphasis) rather than one hard stage.
- A slow level-dependent bias "sag" so the harmonic mix breathes with the program.
- DC blocker after the shaper. Auto-gain from the shaper's analytic small-signal gain.
- HEAT maps to both drive and an internal blend (Density-style), so 0–25 is pure warmth.
- **Saturation LOW CUT** sits before the shaper (wet path only), so the low end isn't driven
  (avoids muddy, intermodulated bass). **Saturation HIGH CUT** sits after the shaper inside the
  oversampled block, before the MIX sum. Both are TPT SVF, so stepping glides.

| CHARACTER | Harmonic recipe | Implementation |
|---|---|---|
| CLEAN | none | shaper bypassed (the saturation cuts and MIX still apply, so CLEAN + MIX works as a parallel band-limited blend) |
| TAPE | mostly 3rd; highs saturate first; soft compression; built-in head bump | symmetric tanh-family curve; HF pre-emphasis before / de-emphasis after; fixed ~70 Hz bump; optional hysteresis-style lag |
| TUBE | 2nd-dominant, some 3rd | asymmetric curve (bias before the shaper, DC block after); a gentle second stage |
| IRON | LF-weighted 3rd and 5th | low-passed copy driven into a gentle shaper and mixed back, so distortion rises in the lows |

### 4.5 Tape Limiter (output soft clipper)
- Linear below the knee. Inside the knee (CEILING − SOFTNESS … CEILING) the curve is
  `y = k + (c − k)·tanh((x − k)/(c − k))` per polarity (k = knee start, c = ceiling). It's
  C¹-continuous at k.
- Tape flavour: gentle HF pre-/de-emphasis around the clipper, so fast transients round off
  first and the response below the knee stays flat.
- Oversampled with ADAA (the antiderivative of tanh is log cosh), plus a hard safety clip at
  ceiling + 0.1 dB for inter-sample overs.
- `SOFTNESS = HARD` makes it a plain clipper.
- Lamp logic per §3.1. The DSP publishes "dB being shaved" for the UI readout.

### 4.6 Meter
- The DSP publishes input level (VU-ballistic, ~300 ms), GR and output level every block through
  a lock-free SPSC FIFO, so switching METER is instant.
- GR mode: the needle runs right → left, as on hardware.

### 4.7 Plumbing
- Report latency (oversampler + ADAA) via `setLatencySamples`. OVERSAMPLE changes latency, so
  consider reporting the 8× worst case always, to keep hosts happy (risk §9.4).
- No allocations or locks on the audio thread. Turn on denormal protection
  (`ScopedNoDenormals`).
- Handle mono, stereo and mono→stereo layouts.

---

## 5. Tech stack

**JUCE 8 + CMake, a framework-free C++20 DSP core, and a React + TypeScript WebView UI.**

- JUCE 8: VST3 / AU / Standalone wrappers, `AudioProcessorValueTreeState` (all switches as
  `AudioParameterChoice`), `dsp::Oversampling`, and the WebView editor with parameter relays.
  The Starter tier covers personal and low-revenue use; check the EULA before selling.
- **VST3 SDK is MIT-licensed since 3.8**, so the format itself raises no licensing issue.
- `/dsp` has no JUCE includes. It's unit-testable and portable (WASM later).
- Alternative: Rust + nih-plug (VST3 + CLAP, no AU). Decide before Milestone 0.

### Repo layout
```
vst-shell/
  CMakeLists.txt            # JUCE + Catch2 via CPM/FetchContent
  dsp/                      # framework-free
    Svf.h  Cut.h  Eq.h  Detector.h  Compressor.h  Character.h  TapeLimiter.h  Meter.h  Smoother.h
    ChannelStrip.h/.cpp     # owns the chain: prepare()/process(block)
  plugin/
    PluginProcessor.*  Params.*  WebEditor.*
  ui/                       # React + TS + Vite → bundled into plugin resources (see docs/UI.md)
    src/components/  StepSwitch  LabelPlate  RowWell  MeterDial  Lamp  CurveScreen  PushButton
  tests/                    # Catch2: DSP unit, null, aliasing, step-click tests
  tools/render/             # offline WAV render CLI for A/B and regression
  docs/  PLAN.md  UI.md  RESEARCH.md
```

---

## 6. UI (summary; the full spec is in `docs/UI.md`)

- One fixed-aspect **1080 × 540** panel, resizable 75–150 %.
- Left: three recessed rows (FILTER · EQ, COMPRESSOR, SATURATION) of stepped bakelite switches,
  with their positions engraved around each knob.
- Right: METER source buttons, a chrome-bezel dial with TAPE/CLIP lamps, and the TAPE LIMITER
  bay with a phosphor curve screen (live operating-point dot) and three switches.
- Materials: hammertone paint, bakelite knobs, engraved black plates, chrome bezels, faceted
  lamp lenses. English labels.

---

## 7. Milestones

| # | Milestone | Done when |
|---|---|---|
| 0 | **Skeleton** | CMake + JUCE builds VST3/AU/Standalone; a pass-through plugin loads in Reaper; `pluginval` strictness 10 passes; a WebView "hello" editor shows |
| 1 | **DSP core + harness** | `/dsp` library, offline render CLI, Catch2 in CI (macOS + Windows) |
| 2 | **Cuts + EQ** | Every switch position matches its analog target within 0.1 dB up to 18 kHz @ 44.1 kHz; stepping through all positions produces no clicks (step-click test: max sample delta under threshold) |
| 3 | **Compressor** | Static curves per KNEE position, attack/release per SPEED, AUTO release with opto memory, SC FILTER, parallel MIX; GR exposed to the meter FIFO |
| 4 | **Saturation + Tape Limiter + oversampling** | 4 character profiles; saturation cuts act on the wet path only (null test: MIX 0 % is unaffected by the cut settings); aliasing < −90 dBFS for a 10 kHz sine at HEAT 100, 2× OS; limiter curve matches spec; lamp logic tested; latency reported, both MIX paths null at 0 % |
| 5 | **Plugin wiring** | All parameters as APVTS choices with smoothing; state save/restore (incl. METER source); latency-compensated bypass |
| 6 | **WebView UI** | Built per `docs/UI.md`; all switches bound (drag, wheel, click-label, keyboard); automation round-trips; meter and lamps live at 30 fps; resizable |
| 7 | **Voicing pass** | Confirm EQ frequencies, KNEE/SPEED tables, character recipes by ear; factory presets (Vocal, Drum Bus, Bass, Mix Bus Glue, Mangle) |
| 8 | **Hardening + release** | CPU < 1.5 % of one core @ 48 kHz / 2× OS on M-series; tested in Reaper, Ableton, Logic (AU), Bitwig; signed and notarized macOS build, Windows installer |
| 9 | *Stretch* | Advanced drawer (slopes, link, FB blend), M/S mode, CLAP, 3-band Warmer-style mode |

---

## 8. Testing & references

- `pluginval` in CI; Reaper as the main dev host.
- **Null tests**: all switches neutral (cuts OFF, EQ 0, DRIVE 0, CLEAN, comp MIX at 25 % vs
  analytic expectation, limiter below the knee) → nulls with the input, minus latency.
- **Step-click tests**: automate each switch through every position on a 1 kHz sine and assert
  no discontinuities.
- **Curve plots**: in-vs-out for each KNEE and SOFTNESS position; harmonic spectra for each
  CHARACTER at HEAT 25/50/100.
- **A/B references** (ears, not cloning): Airwindows ToTape / Console, Klanghelm DC1A,
  TDR Kotelnikov / Nova, PSP MicroWarmer demo.
- Reading: see `docs/RESEARCH.md` §6–7.

## 9. Risks / open decisions

1. **JUCE vs Rust/nih-plug**: decide before Milestone 0.
2. **Stepped-only controls**: they're great for recall but may feel limiting for EQ gain.
   Option: Alt-drag for a "between detents" fine mode, stored as a hidden continuous value.
   Decide in Milestone 6 usability testing.
3. **KNEE/SPEED voicing** is the soul of the plugin, so budget real listening time in
   Milestone 7.
4. **OVERSAMPLE changes latency**: report the worst case, or restrict changes to stopped
   transport.
5. **WebView quirks** in some hosts (focus, keyboard), so smoke-test at Milestone 0.
6. **Licensing / open-source**: GPL lets us borrow from ChowTape / ZL / CTAGDRC / Squeezer;
   closed source means MIT/BSD sources only (Airwindows, Crispy, Frequalizer, hollance).
   Decide before Milestone 1.
7. **Name**: settled. The plugin is **chano 1** by **Xena Labs** ("PG-18" was the working title).

---

## 10. Implementation status (2026-12-13, first pass)

**Written and tested** (`dsp/`, 144k checks in `tests/dsp_tests.cpp`, all passing with g++ 11):
- Full chain in `ChannelStrip.h` with every panel switch, 30 ms smoothing, 10 ms bypass
  crossfade, and meter data (input/output peak, GR, dB shaved, clip flag).
- Cuts and EQ (TPT SVF), compressor (knee table, speed table, AUTO release with opto memory,
  30 % feedback detection, SC filter, parallel mix), four saturation characters with wet-only
  cuts, tape limiter, and a 1×/2×/4×/8× half-band oversampler.
- **Latency is constant at 54 samples** for every OVERSAMPLE setting (shorter settings are
  padded), which closes risk 9.4.
- Tests: latency and null per oversampling factor, filter and EQ responses, compressor
  behaviour, limiter never exceeds the ceiling, switch steps don't click, robustness at
  44.1–192 kHz.
- Rough CPU on the dev VM (stereo, 48 kHz): 1.7 % of one core at 2×, 3.8 % at 8×. Not yet
  optimized.

**Written, not yet compiled**: the JUCE wrapper (`plugin/`, `CMakeLists.txt`). It could not be
built in the environment where it was written (no CMake, no access to JUCE). Build it on the Mac
per `README.md`; expect to fix small compile errors.

**Deviations from the plan above, to revisit:**
- Tests use a tiny built-in runner instead of Catch2 (no dependencies).
- Filters are prewarped SVFs, not yet analog-matched: HIGH CUT 18k and the HIGH shelf cramp
  slightly near Nyquist at 44.1/48 kHz (Milestone 2 item: Vicanek vs Ivantsov).
- Saturation and limiter rely on oversampling only. **ADAA is not in yet**, and the aliasing
  target (< −90 dBFS) is unmeasured.
- Saturation is one stage per character, without the "sag" memory or two-stage structure.
- Compressor: no release hold and no "color" yet. Make-up is a simple −½ × DRIVE.
- LOW CUT uses Q = 1.3 (a 3rd-order filter needs Q > 1 for a bump; the earlier "Q ≈ 0.9" was
  wrong).
- Switching OVERSAMPLE resets the oversampled stages, so that one switch can click while audio
  plays.
- Not started: offline render CLI, CI, presets, voicing.

**Revision 4 (filter/EQ row is now continuous):** LOW CUT, HIGH CUT and the four EQ gains are
free-turning knobs instead of stepped switches, and the EQ range is ±15 dB (was ±3). The rest of
the panel stays stepped. This supersedes "every control is a stepped switch" in §1–§2 and the
"±3 dB is deliberately gentle" note in §3.2 for this row only.
- Parameters: `lowCutPos` / `highCutPos` (knob travel 0–1; first 2 % is OFF, then 20→500 Hz and
  20k→2k Hz, exponential) and `lowGain` / `lowMidGain` / `highMidGain` / `highGain` (dB, 0.1 steps).
  The ids changed, so these six controls come up at their defaults in sessions saved earlier.
- No zipper noise or clicks: knob values pass through a two-stage smoother (`Glide`, 30–40 ms; value
  and slope both continuous) and the filter coefficients are recomputed every sample while moving.
  Test: each knob swept full range 3×/s and jumped at random, values delivered per block of 32, 256
  and 2048 samples, at 50 / 400 / 2500 Hz. Worst case is 2.4× the curvature of a clean sine; a click
  measures in the hundreds to thousands.
- The saturation row's LOW CUT / HIGH CUT are still stepped.

**Update, same day:** the JUCE wrapper now builds on macOS against JUCE 9.0.7 (from `./JUCE`),
and the plugin loads and passes audio.

**Panel UI (Milestone 6), first pass, written but not yet built into the plugin:**
- `ui/index.html`, `ui/panel.css`, `ui/panel.js`: the board-51 panel in **plain HTML/CSS/JS with
  no build step** (a deviation from the React + Vite plan: nothing to install, and the files are
  embedded straight into the plugin). It can be ported to React later if the UI grows.
- `plugin/PluginEditor.*`: a WebView editor. Each switch binds to its parameter through a
  `WebComboBoxRelay` with the parameter's id; BYPASS uses a toggle relay; meters, lamps and
  "dB shaved" arrive as a 30 Hz `meters` event.
- Working in a browser preview: drag, wheel, click-a-label, double-click reset, keyboard,
  meter source switching, live limiter curve, scaling 75–150 %.
- Not done: host-automation gesture begin/end, hover tooltips beyond the native title,
  bundled fonts (uses the PT Sans Narrow / PT Mono that ship with macOS), Windows testing.
