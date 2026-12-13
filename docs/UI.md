# chano 1 — UI Specification

*Plugin name: **chano 1** ("PG-18" was the working title).*

*Revision 2 · 2026-12-13 (saturation row: HEAD BUMP → LOW CUT + HIGH CUT) · source of truth: design board 51 "chano 1 · refined" on the design
canvas (https://claude.ai/artifact/DZ1YUqvZdKZvajDU6XDjdG). Rounds 1–4 on that canvas are the
exploration history.*

## 1. Concept

A Cold War-era Soviet industrial instrument panel: hammertone-painted steel, bakelite stepped
rotary switches with engraved positions, black engraved label plates, chrome-bezel meter,
faceted indicator lamps and a phosphor display. It takes the layout from the "rod indicator"
control-room grid (board 22), the switches from the rotary switch bank (board 36), and the
sectioned rows and tape limiter bay from boards 42 and 50.

Visual research sources: Chernobyl/RBMK control-room panels, Soviet oscilloscopes (С1 series),
the Polivoks synth, the R-105 field radio, IN-14/IN-9 gas-discharge tubes, IV-11 VFD tubes, Soyuz
"Neptun" consoles and Globus navigators, and M4200 panel meters.

## 2. Canvas and layout

- **Base size 1080 × 540 px**, fixed aspect ratio, resizable 75 % – 150 % (corner grip; scale is
  saved per instance).
- Frame: 10 px border `#1f2420`; four slotted screws inset 6 px at the corners, rotated
  randomly.
- Content padding 18 px top · 26 px sides · 20 px bottom. Vertical gap 12 px.

```
┌─────────────────────────────────────────────────────────────────────────────────────────┐
│ [CHANO 1 CHANNEL STRIP]  FILTER·EQ ▸ COMPRESSOR ▸ SATURATION ▸ TAPE LIMITER   ● POWER [BYPASS]│ header, 34 px
├──────────────────────────────────────────────────────────────┬──────────────────────────┤
│ ▌F│ LOW CUT │ HIGH CUT │ LOW │ LOW MID │ HIGH MID │ HIGH      │ METER [INPUT][GR][OUTPUT]│
│ ▌I│                                                          ├──────────────────────────┤
├──────────────────────────────────────────────────────────────┤  (dial)   ● TAPE         │
│ ▌C│ DRIVE │ KNEE │ SPEED │ RELEASE │ SC FILTER │ MIX          │           ● CLIP         │
├──────────────────────────────────────────────────────────────┤──────────────────────────┤
│ ▌S│ CHARACTER │ HEAT │ LOW CUT │ HIGH CUT │ OVERSAMPLE │ MIX   │ TAPE LIMITER   −1.1 dB   │
│ ▌A│                                                          │ [ phosphor curve screen ]│
│   │                                                          │ CEILING SOFTNESS OUTPUT  │
└──────────────────────────────────────────────────────────────┴──────────────────────────┘
        left column: flex 1 (≈704 px)                              right panel: 286 px, gap 18
```

- Row contents: FILTER · EQ = 6 switches; COMPRESSOR = 6; SATURATION = 6 (CHARACTER, HEAT,
  LOW CUT, HIGH CUT, OVERSAMPLE, MIX). LOW CUT / HIGH CUT appear twice, so the row tag is
  the only disambiguation; tooltips and `aria-label` must say "Saturation low cut", etc.
- **Rows**: three equal-height recessed wells (gap 10 px, padding 6 px, radius 4).
  - Each row starts with a 30 px vertical **row tag**: black plate, two small screw heads, and
    rotated text (FILTER · EQ / COMPRESSOR / SATURATION).
  - Switch cells share the remaining width equally (gap 6 px), so rows with 5 or 6 switches get
    wider cells automatically.
- **Right panel**: 286 px, its own recessed well, padding 12/14, three bands stacked with
  12 px gaps:
  1. METER row (label 44 px + three pushbuttons, 34 px tall)
  2. Dial (126 px) + lamp column (TAPE, CLIP)
  3. TAPE LIMITER bay (fills the rest): title row with "dB shaved" readout, curve screen
     (66 px tall), three switches

## 3. Design tokens

### Color
| Token | Value | Use |
|---|---|---|
| `paint.base` | linear 170°: `#4b564e → #434d46 → #3c453f` | panel hammertone base |
| `paint.frame` | `#1f2420` | outer border |
| `well.bg` | rgba(0,0,0,.28) → rgba(0,0,0,.16) + inset shadow `0 2px 5px rgba(0,0,0,.55)` | recessed rows / panel |
| `cell.bg` | `#3b443e → #333b36` | switch cell |
| `plate.bg` | `#1b1d1b → #0d0e0d`, top highlight rgba(255,255,255,.12) | engraved label plates |
| `ink.primary` | `#f1efe6` | plate text |
| `ink.engrave` | `#e4e2d6` + text-shadow `0 1px 0 rgba(0,0,0,.6)` | position labels |
| `ink.muted` | `#c9c7bb` | secondary text |
| `accent.selected` | `#ffcf3a` + glow `0 0 6px rgba(255,200,60,.55)` | selected position, limiter bay ink |
| `accent.bay` | `#9a7a35` | limiter bay outline |
| `lamp.tape` | `#ffb22a` (core) / `#8a5400` (edge) | amber lamp |
| `lamp.clip` | `#ff3b2a` / `#a30d06`; off: `#5a1a14 → #1a0f0c` | red lamp |
| `lamp.power` | `#3fd65a` | power lamp |
| `dial.face` | `#f3eedb → #e2dac2`, red zone `#b3261c`, ink `#1b1d1b` | meter |
| `phosphor` | trace `#7dff9a` (glow `#3fd65a`), graticule `#173a22`, glass `#0b100c` | curve screen |
| `button.idle` | `#e9e5da → #cfcabb`, 3 px bottom shadow `#0d0e0d` | pushbuttons |
| `button.active` | radial `#fff1b8 → #ffcf3a → #d99a12`, inner glow | selected pushbutton |

### Type
- **PT Sans Narrow 700** for labels, plates and headings (uppercase, letter-spacing 1.5–5 px).
  - Model name: 26 px / 5 px tracking.
  - Switch names: 12 px / 1.5 px.
  - Row tags: 13 px / 3 px.
- **PT Mono 400** for position labels (10 px), the signal path line (12 px) and readouts.
- Both have Cyrillic, which keeps a future Russian-label skin cheap.

## 4. Materials (textures)

All procedural: no bitmaps, so the UI scales cleanly.

| Material | Recipe |
|---|---|
| **Hammertone paint** | Base gradient + soft vignette (`radial 70%×60%`, edge rgba(0,0,0,.22)) + two large faint tonal blobs. Overlay SVG: `feTurbulence` fractalNoise **0.035**, 3 octaves → `feDiffuseLighting` (light at azimuth 225°, elevation 58°, surfaceScale 1.6), blended `soft-light` at **16 %** for dimpled relief. Plus a second turbulence at 1.1 (grain, desaturated) at **10 %** soft-light. Keep it subtle: no repeating dot patterns. |
| **Bakelite knob** | Skirt: `repeating-conic-gradient(#0c0908 0 5°, #2a201b 5° 10°)` (knurl). Cap (inset 5 px): conic swirl `#1b1411 / #34271f / #150f0c / #2d211b / #120d0b` + top-left sheen `radial rgba(255,236,214,.26)`. Bar pointer 10 px wide, overhanging 4 px, with a molded highlight. Engraved tick 4 × 12 px filled `#f1efe6` (`#ffcf3a` in the limiter bay). Drop shadow `0 6px 8px rgba(0,0,0,.6)`. |
| **Engraved plate** | `plate.bg` gradient, 2 px radius, top highlight; text with a slight bottom shadow. |
| **Chrome bezel** | `conic-gradient` alternating `#e9ebe6 / #8d928d / #f4f5f1 / #7c817c` (8 stops) for a spun-metal look. |
| **Meter glass** | 135° linear highlight rgba(255,255,255,.35 → 0 at 42 %) over the face; face inset shadow. |
| **Lamp lens** | Chrome bezel + lens: `repeating-conic-gradient(rgba(255,255,255,.16) 0 15°, rgba(0,0,0,.12) 15° 30°)` (facets) over a radial core. When on, outer glow `0 0 18px 4px` in the lamp color. |
| **Phosphor screen** | Glass `#0b100c`, inset shadow; graticule; scanlines `repeating-linear-gradient(180deg, rgba(255,255,255,.04) 0 1px, transparent 1px 3px)`; diagonal glare; trace with a `drop-shadow` glow. |

## 5. Components

### StepSwitch (the core control)
- **Cell**: 86 × 84 px dial area + name plate.
  - Knob is 44 px, centered at (43, 44).
  - Position labels sit on an ellipse (rx 37, ry 36) over a **240° sweep** (−120° … +120°),
    evenly spaced for 4–6 positions.
  - The limiter bay variant is 78 × 72, with a 40 px knob and rx 34 / ry 32.
- **Selected label**: `accent.selected` with glow. Others use `ink.engrave`.
- **Knob angle** = −120° + index × 240° / (n − 1). Animate 80 ms ease-out with a 6 % overshoot,
  for a mechanical detent feel.
- **Interaction**:
  - Drag vertically: one step per 24 px. Shift = 48 px per step.
  - Mouse wheel: one step per notch.
  - Click a position label to jump to it.
  - Double-click the knob to return to the default.
  - Keyboard: ↑/→ next, ↓/← previous, Home/End.
  - Fires begin/end gesture for host automation.
- **Accessibility**: implemented as `role="slider"` on a focusable element, with
  `aria-valuetext` = position label (e.g. "Release, Auto"). It shows a 2 px `#ffcf3a` focus
  ring.

### RowWell / RowTag
- Described in §2. Tag text: FILTER · EQ, COMPRESSOR, SATURATION.

### PushButton group (METER)
- Three buttons, exclusive. Idle = cream, active = lit amber. Press depth 2 px.

### MeterDial
- 150 px design, rendered at 0.84 scale (126 px).
- Face legend changes with the source:

| Source | Legend | Scale | Needle |
|---|---|---|---|
| INPUT | "INPUT · VU" | −20 … +3 VU | left → right |
| GR | "GR · dB" | 0 … −20 dB | **right → left** |
| OUTPUT | "OUTPUT · dBFS" | −20 … 0 | red zone above −3 |

- Numeric readout under the pivot (PT Mono 15 px).
- Needle ballistics: VU 300 ms for INPUT/OUTPUT; GR follows the DSP value with 50 ms
  smoothing.

### Lamp
- 38 px (bezel included). States: off / on.
- TAPE: on while the limiter shaves > 0.1 dB, held 300 ms.
- CLIP: on for 2 s after an over. Click to reset.
- POWER: 12 px, green; dims to 30 % when bypassed.

### CurveScreen (Tape Limiter)
- 236 × 66 viewBox.
- Draws the static transfer curve for the current CEILING + SOFTNESS, a dashed red ceiling
  line labelled "CEILING", and an axis note "IN →".
- **Live operating-point dot** (`#ffcf3a`, r 3.5) at the current peak input level.
- Header readout "−x.x dB shaved" (amount the limiter is currently reducing).

### Header
- Model plate "CHANO 1 / CHANNEL STRIP", the signal-path line, the POWER lamp, and the BYPASS
  button (dark brown bakelite, latched when active: text turns amber and the panel desaturates
  10 %).

## 6. States to design and test
1. Default (board 51: METER = OUTPUT, TAPE lit, CLIP off).
2. METER = GR (needle right → left, GR legend).
3. CLIP lit (red glow; the dB readout turns red).
4. Bypassed (power lamp dim, plates unchanged, meter shows input).
5. Focus/keyboard navigation through all 20 switches in reading order.
6. 75 % and 150 % scale (check that the 10 px position labels stay legible at 75 %; floor at
   9 px).

## 6b. Continuous knobs (filter / EQ row)

LOW CUT, HIGH CUT, LOW, LOW MID, HIGH MID and HIGH use the same bakelite knob and 240° sweep but
turn freely. The engraved marks are a scale (OFF · 30 · 60 · 120 · 250 · 500; OFF · 12k · 8k · 5k ·
3k · 2k; −15 … +15 in fives) and clicking one jumps to it. The name plate shows the exact value
in amber while the knob is hovered, focused or moving. Drag: full travel in 180 px, EQ snapping to
0.5 dB; Shift = 5× finer (0.1 dB). Wheel and arrow keys nudge; double-click resets (OFF / 0 dB).
Drags are reported to the host as one automation gesture.

## 7. Implementation notes

> **As built (first pass):** plain HTML/CSS/JS in `ui/` with no build step, embedded with
> `juce_add_binary_data` and served by the editor's resource provider. `panel.js` holds the
> label table (keep it in step with `plugin/Params.cpp`). The notes below describe the original
> React plan and still apply if the UI is ported.

### Original plan (React + JUCE WebView)
- `ui/` = Vite + React + TypeScript. One `<StepSwitch param="comp.release" />` per control,
  bound to JUCE's `WebSliderRelay` (choice index ↔ normalized value).
- Position labels come from the parameter's choice list (single source of truth in `Params.cpp`).
- Meter, lamp and "dB shaved" values arrive via a native → JS event at 30 fps. Interpolate
  needle motion on `requestAnimationFrame`.
- Textures are CSS + one inline SVG filter layer. Render the hammertone layer once into a
  cached canvas/bitmap at the current scale, to keep GPU cost near zero.
- Fonts are bundled (OFL), not loaded from the network.
