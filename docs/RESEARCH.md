# Research Notes — Open-Source Compressors, EQs, Saturators

Survey done 2026-12-13 (web pass, then a GitHub source-code pass — §7) for the channel strip in `PLAN.md`. Goal: where to look for implementation
ideas, and what actually makes EQ curves and compression sound *musical*.

> **License rule of thumb.** MIT / BSD / ISC → OK to borrow code (keep the notice).
> GPL / AGPL → **read for ideas only**, unless we release this plugin under GPL as well.
> "check" = license not verified in this survey, so look before copying anything.

---

## 1. Repos worth reading

### Compressors
| Repo | License | What to study |
|---|---|---|
| **p-hlp/CTAGDRC** (+ simplified `p-hlp/smplcomp`) | GPL-3 | Clean JUCE feed-forward compressor that follows the Giannoulis/Reiss paper. Has a smoothed peak detector, **auto attack/release from crest factor**, lookahead, auto makeup, and a README that explains each block. The best "textbook done right" reference. |
| **mzuther/Squeezer** | GPL-3 | **Both feed-forward and feedback** topologies, linear/log/smooth release curves, **opto and FET detector models**, peak and RMS, side-chain HPF/LPF. Reviewers note it generates harmonics in FET + peak mode. Best reference for comparing topologies side by side. |
| **ZL-Audio/ZLCompressor** | AGPL-3 | Modern, polished, heavily SIMD'd (Google Highway) JUCE compressor built on the pamplejuce template. Read it for architecture and UI polish. |
| **airwindows** (ButterComp, Pressure4–6, Dynamics2) | MIT | Unconventional and very "musical" designs. ButterComp runs **four compressors per channel, split by waveform polarity and alternating every sample**, which adds airy 2nd harmonic. Pressure4's stereo link is modeled on hardware diode bridges. |
| **hollance/mda-plugins-juce** (Dynamics) | MIT | Tiny, readable compressor/limiter/gate. Good for skeleton code you can copy. |
| **Faust `compressors.lib`** | LGPL + exception (compiled output can be any license) | Reference gain computers, RMS/peak, FF/FB variants. Prototype curves in Faust, then port. |
| **voidqk/sndfilter** | MIT | Small C compressor with lookahead and knee. Easy to copy as a reference. |
| **DiffAPF/torchcomp** | MIT | Differentiable compressor in PyTorch. Use it to **fit our compressor's curves to a reference plugin's measured output** during voicing. |
| codeberg armin/saftpumpe | check | Tiny VCA bus compressor: soft knee, program-dependent auto release, plus tanh "warmth". A good minimal "glue" example. |

### EQs and filters
| Repo | License | What to study |
|---|---|---|
| **ZL-Audio/ZLEqualizer** | AGPL-3 | Six filter structures (min-phase, SVF, parallel, matched/mixed/linear phase), dynamic EQ, side-chain filters, up to 96 dB/oct slopes. **Cites Vicanek's matched filters** (see §2). Best modern EQ codebase to read. |
| **ffAudio/Frequalizer** | BSD-3 | Classic JUCE parametric EQ with an analyzer. Good **UI curve drawing and FIFO pattern** reference. |
| **hollance/ThreeBandEQ** | MIT | Minimal JUCE + CMake EQ. Fine to copy the scaffold. |
| **ABSounds/EQP-WDF-1A** (+ SMC 2024 paper, UPF thesis) | GPL-3 | Pultec EQP-1A **passive EQ modeled with Wave Digital Filters** using `chowdsp_wdf`. Shows how a real passive-curve EQ is modeled. |
| **consint/Pult-EQ** | GPL-3 | Pultec-style EQ built in HISE from **Faust's WDF Pultec example + Airwindows Tube2**. Up to 16× OS with polyphase/FIR choice, M/S. |
| **Chowdhury-DSP/chowdsp_wdf** | check (BSD-style) | Header-only WDF library. Use it if we ever model a real passive EQ or transformer. |

### Saturation / tape / console
| Repo | License | What to study |
|---|---|---|
| **jatinchowdhury18/AnalogTapeModel** (ChowTape) | GPL-3 | Physical tape model (hysteresis, bias, loss filters, wow/flutter), oversampling, pre/post-emphasis. Based on a DAFx 2019 paper. **Gold standard open tape saturator.** |
| **Chowdhury-DSP/chowdsp_utils** | per-module: `chowdsp_math` BSD-3; **waveshapers, filters, eq, compressor, dsp_utils = GPL-3** | Waveshapers with ADAA, oversampling, compressor helpers, conformal-map filter design, parameter/preset utilities. |
| **Chowdhury-DSP/BYOD** | GPL-3 | Many distortion circuits as blocks. Lots of nonlinear filter ideas. |
| **airwindows** (Density, Console*, Tube2, ToTape, Spiral, PurestDrive) | MIT | Short, idiosyncratic, great-sounding saturators. Density also works at **negative settings as "un-saturation"**, and its dry/wet blend makes the curve gentler at low amounts. Console sums in a way that sounds more spacious. Borrowable. |
| **baconpaul/airwin2rack** | MIT (core) | All Airwindows algorithms in one registry with a JUCE build. Easiest way to A/B and read them. |
| Jatin's ADAA notebook (CCRMA) + `math-dsp` Rust crate (`adaa.rs`) | notes / check | First- and second-order ADAA with worked tanh/soft-clip/hard-clip antiderivatives and the near-equal-samples fallback. |

---

## 2. Making EQ curves musical

1. **Proportional Q on bells (API-style).** API's "proportional Q" makes the band **wider at
   small gains and narrower at large gains**. Small moves sound broad and gentle; big moves
   become focused. On a proportional-Q design, Tape Op measured Q ≈ 1 at ±3 dB, 1.6 at ±6 dB and
   3.6 at ±15 dB. → Ship a `Proportional Q` toggle (default ON). The Q knob then scales that
   curve instead of setting Q directly.
2. **Match the analog curve, no cramping.** A plain bilinear transform squashes bells and
   shelves as they approach Nyquist. Vicanek's papers give biquad coefficients whose magnitude
   matches the analog prototype for lowpass, bandpass, highpass and peaking filters, plus
   matched 1-pole and 2-pole shelves. ZLEqualizer cites exactly these, and SSL markets
   "anti-cramping" in Channel Strip 2. → Use Vicanek matched designs for every band. That fixes
   the "brittle top end" problem of cheap EQs at 44.1/48 kHz.
3. **Modulation-safe structure.** ZL found an SVF can share the same magnitude and phase as a
   min-phase biquad but **behave differently under modulation**. → Run coefficients in a TPT SVF
   form (or interpolate SVF params). Knob sweeps and automation stay smooth while the static
   curve stays matched.
4. **Asymmetric boost vs cut.** Pultec boost and cut use **different curves and frequencies**,
   so doing both at once leaves a resonant bump with a dip above it (the "low-end trick").
   → v1.5: an `LF Pultec` mode where the low shelf boost gets a resonant corner bump and a
   separate, slightly higher cut shelf.
5. **Gentle shelves with a little "personality".** Use matched 2-pole Butterworth shelves by
   default. Add an optional shelf `Q > 0.707` that gives a small overshoot/dip around the
   corner, which makes it sound "analog". Keep the overshoot small (≤1 dB).
6. **Musical frequency choices.** API picked its frequency points **for musical usefulness, not
   round numbers**. → Log-scaled knobs with soft detents at curated frequencies (e.g. 50, 100,
   200, 400, 800, 1.5k, 3k, 5k, 8k, 12k). Fine adjustment with modifier-drag.
7. **Wide Q for sweetening, narrow for fixing.** SOS: high-Q bands tend to ring. Gloss usually
   means about 1 dB with a wide bandwidth. → Default new bells to Q ≈ 0.7 and clamp boosting
   Q ≤ 4. Narrow Q is mainly for cuts.
8. **A little EQ amp color (optional).** API's sound partly comes from the filter-amp
   distortion. Saturating SVF integrators directly can sound muddy (KVR), so add any color
   *after* the EQ (an "EQ drive" of a few tenths of a dB of soft clip) rather than inside the
   filters.

## 3. Making HP / LP filters musical

1. **Resonant HPF bump.** Many analog HPFs peak at the corner. A **Neve 1073 HPF at 50 Hz
   shows a bump**, and a resonant HPF on a kick tightens the sub *and* lifts the fundamental.
   → `HPF Resonance` (Q 0.5–1.4, default 0.707). Around 0.9–1.1 gives the "1073" bump.
2. **Slope choice.** 6/12/18/24/36/48 dB/oct. SSL Channel Strip 2 uses an **18 dB/oct HP and a
   12 dB/oct LP**, and Pultec's HLF-3C filters are 12 dB/oct. → Default HP 18 dB/oct and LP
   12 dB/oct. Build steep slopes from cascaded Butterworth sections (one Q per section), with
   the resonance applied only to the last section.
3. **LP without cramping.** A bilinear-transform LP set high (15–20 kHz) at 44.1/48 kHz gets
   much steeper near Nyquist than the analog filter. Use **Vicanek matched LP**, or run the LP
   inside the oversampled block when it's post-drive.
4. **LP placement.** Pre-drive LP darkens the source. **Post-drive LP tames the harmonics the
   saturator just made**, which is the classic way to make heavy drive sound expensive rather
   than fizzy. → `LPF Position: Pre / Post-Drive`.
5. **Gentle "air" LP.** Q 0.5–0.6 (Bessel-like) gives a soft roll-off with no peak. Expose
   this as `LP Soft`.

## 4. Making compression musical

1. **Feedback sounds smoother; feedforward is more precise.** SOS: **feedback compressors tend to
   sound smoother and more musically satisfying**, and many classic FET, tube and opto units are
   feedback designs. They also tend to self-correct overcompression. Digital designs usually
   prefer feedforward for stability and predictability.
   → `Topology` knob that blends FF↔FB detection (Squeezer offers both). Warmer-style default
   ≈ 30% FB.
2. **Program-dependent release.** LA-2A, EL-OP and Fairchild-style units **adapt their release
   to the material**, which reduces pumping and the distortion that comes from attack/release
   cycling. TDR Kotelnikov splits **separate releases for peak and RMS content** using crest
   factor, and speeds up the peak release on sparse transients. CTAGDRC automates attack and
   release from crest factor too.
   → Auto Release = dual path: a fast peak path (~50–150 ms) plus a slow RMS path
   (~0.5–2 s), mixed by crest factor (`peak²/rms²` with ~200 ms detectors, as in OpenAL's
   mastering limiter).
3. **Opto "memory".** Opto cells release fast at first, then slowly, and they release more
   slowly the longer and harder they've been compressing. → Model it with a two-stage release
   whose slow-stage weight grows with integrated GR. This is the single biggest "smoothness" win.
4. **Detector maths gotchas.** The smoothed *decoupled* peak detector makes the effective
   release ≈ attack + release. The *branching* detector interacts badly when release ≈ attack
   (JUCE forum). → Smooth **gain reduction in the dB domain** after a branching detector, and
   enforce release ≥ 2× attack internally.
5. **Soft knee where ratio grows with GR.** Some "transparent" hardware has no ratio knob
   at all, just a very soft knee where the **ratio rises gradually as gain reduction
   increases** (SOS, Hazelrigg VNE). That's exactly what our Warmer-style `Knee` knob should
   feel like at its soft end.
6. **Side-chain HPF on by default.** The VNE puts a 6 dB/oct roll-off below 150 Hz in the
   detector so lows don't trigger the compressor. → SC HPF defaults to 6 dB/oct @ 90 Hz
   (adjustable, 12 dB option).
7. **Stereo link like a diode bridge.** Pressure4's linked mode models hardware diode bridges.
   → Link = blend of max(L,R) and mean(L,R) detection, default 70% max / 30% mean. Hard max-link
   tends to collapse the image.
8. **Don't overcompress.** Feedforward designs need care so a transient doesn't get pushed
   *below* the body of the sound (KVR). → Cap GR change per ms at fast Speed settings, and test
   with drum loops.
9. **A little color from gain reduction.** FET and peak-detector compressors add harmonics as
   fast gain changes modulate the waveform (Squeezer FET + peak). → Optional `Color` (0–20%):
   when attack is very fast, let a bit of the gain-modulation distortion through instead of
   smoothing it all away, and add a GR-proportional touch of drive to the saturator input.
10. **Experimental: "Butter" mode.** Use the ButterComp idea (MIT): separate detectors for the
    positive and negative half-waves, alternating every sample. Ship it as a hidden or "Lab"
    setting if it voices well.

## 5. Making saturation musical

1. **Smooth, low-order first.** Symmetric curves give **odd harmonics**. Asymmetric curves give
   **odd + even** and a fuller sound with more low end (SOS). Asymmetric shapers also make DC
   (Timoney/Lazzarini), so always add a DC blocker. Real tube harmonic proportions **change with
   gain**: mostly low and even at low drive, more and higher at high drive (KVR). → Choose curves
   whose Taylor series is dominated by the 2nd/3rd terms at low levels (`tanh`, `x/(1+|x|)`,
   cubic soft clip), and put `Bias` before the shaper.
2. **Filter → shaper → filter, more than once.** Experienced devs prefer **several gentle
   stages with filters between them** over one static curve (KVR). → `Drive` = two cascaded
   gentle stages with a tilt/emphasis filter before each and de-emphasis after, rather than one
   hard stage. It's cheap and sounds far more "analog".
3. **Frequency-dependent drive.** Lows usually hit the curve first (SOS). Tape adds head bump
   plus HF pre-emphasis. → `Character` sets the emphasis tilt: Tape = HF pre-emphasis + head
   bump; Iron = LF-heavy; Tube = flat + asymmetric.
4. **Memory, not just a curve.** Jatin points out that **static sine-wave harmonic analysis
   doesn't capture tape's real nonlinear behavior** (hysteresis). → Add cheap state: a slow
   level-dependent bias shift ("sag"), or a 1-pole lag in the feedback of the shaper. Air-G Volt
   (built on Airwindows) uses **power-supply sag stages** between ButterComp-style compressors
   for glue.
5. **Anti-aliasing.** ADAA (Parker/Zavalishin/Le Bivic, DAFx 2016; Bilbao et al. 2017) works at
   low oversampling. Use **1st-order ADAA + 2× OS** as the realtime default. For curves without
   a closed-form antiderivative, **LUT-integrated ADAA (DAFx 2025)** or piecewise-polynomial
   ADAA (DAFx 2023) avoid the symbolic maths.
6. **Gentle at low settings.** Airwindows Density's dry/wet blend means the curve **gets gentler
   the less you saturate**. → Map `Amount` to both drive and blend, so 0–30% is pure warmth.
7. **Level-match everything.** Auto-gain from the analytic small-signal gain keeps A/B honest.
   Louder always "sounds better".
8. **Post-drive LP** (see §3.4) is the finishing move for anything above mild drive.

---

## 6. Papers / references to keep open
- Giannoulis, Massberg, Reiss: *Digital Dynamic Range Compressor Design — A Tutorial and Analysis* (JAES 2012)
- Vicanek: *Matched Second Order Digital Filters* (2016), *Matched One-Pole Digital Shelving Filters* (2019), *Matched Two-Pole Digital Shelving Filters* (2024)
- Zavalishin: *The Art of VA Filter Design* (TPT/SVF)
- Parker, Zavalishin, Le Bivic: *Reducing the Aliasing of Nonlinear Waveshaping Using Continuous-Time Convolution* (DAFx 2016)
- Bilbao, Esqueda, Parker, Välimäki: *Antiderivative Antialiasing for Memoryless Nonlinearities* (IEEE SPL 2017)
- Gabrielli: *Simplifying ADAA with Lookup Table Integration* (DAFx 2025)
- Chowdhury: *Real-time Physical Modelling for Analog Tape Machines* (DAFx 2019)
- Barrera et al.: *Modeling the Pultec EQP-1A with Wave Digital Filters* (SMC 2024)
- Timoney & Lazzarini: *Saturation non-linearities for Virtual Analog filters*
- SOS: *Compressor Topology — Feed-forward or Feedback?* (Feb 2023)

---

## 7. GitHub source-code deep dive (2026-12-13)

Each repo below was cloned and its DSP source read. Licenses come from each repo's LICENSE file.

### More repos found by star-sorted search
| Repo | ★ | License | Why it matters |
|---|---|---|---|
| **FilTer87/VST-AnalogChannel** | 46 | GPL-3 | **Closest prior art to this project**: a musical, limited-control channel strip with Airwindows-ported saturation (Tape/Tube), HPF/LPF with a "Bump" option, Baxandall shelves + **dynamic-Q (API-like)** bells, an opto "Warm" compressor with adaptive timing, a comp pre/post-EQ switch, and **10 ms crossfade bypass per section**. |
| **blablack/nine-strip** | 46 | AGPL-3 | JUCE channel strip built entirely from Airwindows algorithms (Channel9 console, Capacitor2 HP/LP, Baxandall2, Pressure4). Shows how to wrap MIT Airwindows code in a modern JUCE/CMake plugin. Console saturation can sit pre or post. |
| **magnetophon/lamb-rs** | 139 | AGPL-3 | Rust/nih-plug lookahead compressor "soft as a lamb". Its ideas on gain-curve smoothness are the best we found (see below). |
| **ZL-Audio/ZLWarm**, **ZLInflator** | 51 / 63 | GPL-3 | Small, readable saturators with an Inflator-style polynomial curve and a "warm" asymmetry control. |
| **spensbot/crispy** | 67 | MIT | Saturator with separate **Odd** and **Even** controls, pre-saturation HP/LP (exciter-style) and an RMS-matched bypass. Code can be borrowed. |
| **robbert-vdh/nih-plug** | 3k | ISC | The Rust framework, in case we switch. `httnn/nih-plug-webview` (ISC) gives it a webview UI. |

> ⚠️ Search also turned up repos claiming to be **commercial plugins** (e.g. a "FabFilter Pro-Q 2" repo marked MIT, a "Goodhertz Tupe for Windows" repo). Those are almost certainly piracy or malware lures. **Don't clone or run them.**

### Compressor code insights
- **CTAGDRC (`Source/dsp/`)**: the gain computer runs **first**, and the attack/release
  ballistics then smooth the **gain-reduction signal in dB** (not the input level). Auto timing
  in `CrestFactor.cpp` uses 200 ms peak² and RMS² detectors, then
  `attack = 2·maxAttack / crest²` and `release = 2·maxRelease / crest² − attack`.
  `LevelDetector.cpp` implements both the branching and the decoupled detector, so it's a good
  side-by-side reference. Stereo detection is max(|L|,|R|).
- **Squeezer (`gain_stage_optical.cpp`)**: the **opto model is just GR-dependent time
  constants**. A pseudo cell resistance `R = 480 / (3 + GR_dB)` gives attack = R/10 ms and
  release = R ms: 16/160 ms at 0 dB GR, 5/53 ms at 6 dB, ~2/18 ms at 24 dB. In other words,
  **the harder it's working, the faster it moves**, plus a soft "cell saturation" that limits
  how far it lags the ideal GR (`24 − 24/(1 + diff/24)`). It's cheap and sounds opto. Squeezer's
  FET stage is instant (no extra lag), so its character comes from the detector curve.
- **chowdsp compressor (`chowdsp_compressor/`, GPL-3)**:
  - **Feedback gain computer uses a different knee constant**, `(ratio − 1)/(2·knee)` instead of
    `(1 − 1/ratio)/(2·knee)`, and `y = (x/T)^(1−ratio)` above the knee. This is the correct way to
    keep the *effective* ratio the same when the detector sees the output.
    → Use this for our FF↔FB blend.
  - **Return-to-threshold peak detector**: on release it decays toward the *threshold* level,
    not toward zero, so recovery is quicker and closer to hardware.
- **ChowTape compression (`Processors/Compression/`)**: a very soft tape curve in dB,
  `log(x_dB + window + 1) − dbPlus − x_dB`, with a **slew limiter on the gain** for
  attack/release. Note that attack and release are swapped when slewing gain rather than level.
  A good model for the "tape" region of our Knee knob.
- **lamb-rs (README/design)**:
  1. **Shaped attack/release curves** (a slice of a sine at shape = 0) instead of plain
     exponentials.
  2. **No discontinuity in the derivative of GR**, so the gain never snaps direction. It stays
     smoother at short times.
  3. **Release hold** stops the gain rising if it would just have to come back down, which
     removes LF distortion while keeping level.
  4. **Adaptive release** turns it into a leveler.
  → Add (2) and (3) to our ballistics. They're the cheapest route to a "beautiful" GR trace.
- **Airwindows ButterComp2 (MIT)**: separate envelope targets for the positive and negative
  half-waves, gain = `(1/target)²`. **Recovery slows while the output is high**
  (`divisor = k/(1+|lastOutput|)`), which is a feedback-flavored, program-dependent release in
  one line.

### EQ / filter code insights
- **ZLEqualizer has moved past Vicanek.** Its current coefficient code
  (`source/dsp/filter/iir_filter/coeff/ivantsov_*`) implements **Yuriy Ivantsov, *On the Ideal
  Bilinear and Biquadratic Digital Filter* (2025)** and *On the State Space of a Linear Digital
  Filter* (2025). It's analog-matched design that stays smooth through Nyquist, with an SVF form
  for modulation. Vicanek is still cited. → **Read the Ivantsov papers before writing our
  coefficient code.** They may supersede the Vicanek plan (AGPL code, so ideas only).
- **AnalogChannel**: HPF/LPF "Bump" is simply **Q 0.707 → 1.0**. Shelves are **Baxandall**
  (broad, gentle, musical) with a separate Mid-Cut. Bells use dynamic Q.
  → Consider Baxandall-style shelves as our default LF/HF type.
- **nine-strip** uses Airwindows **Capacitor2** for HP/LP. It's MIT and worth A/B-ing against
  textbook Butterworth for "soft" filters.
- **ChowTape ToneControl**: a matched **pre-emphasis / de-emphasis** tilt pair around 500 Hz
  (adjustable 100 Hz–4 kHz), wrapped around the nonlinearity, with 50 ms parameter slewing and
  per-sample coefficient recompute only while smoothing. This is exactly the structure our Drive
  `Character` needs.

### Saturation code insights
- **chowdsp `ADAAWaveshaper` (GPL-3)**: **second-order ADAA with lookup tables** for f, AD1 and
  AD2 (built async at init). It defaults to **"MinusX" mode**, where ADAA is applied to
  `f(x) − x` and `x` is added back. The clean part of the signal then bypasses ADAA's slight
  HF droop and only the distortion gets anti-aliased. There's an optional HF-compensation
  shelf, and it adds exactly **1 sample of latency** (to report). → **Copy the MinusX idea**
  (it's an idea, not code). It's the trick that keeps ADAA transparent at low drive.
- **Airwindows Density (MIT)**: the shaper is `sin(|x|·π/2)` clamped at π/2, which saturates
  smoothly to exactly 1. **Negative settings use `1 − cos(…)`** ("starved" / un-saturation).
  Fractional amounts crossfade between clean and shaped, and integer amounts cascade stages. A
  1-pole **highpass before the shaper** (a lowpass subtracted from the input) means the lows
  bypass the saturation. → A tidy MIT building block for our "Tube/Iron" modes.
- **ZLWarm (GPL-3)**: Inflator-style **4th-order polynomial per half-wave**
  `x·(d + x(c + x(b + a·x)))` with built-in auto-compensation. A "warm" control crossfades the
  negative half-wave to a *different* polynomial, which gives controllable asymmetry and even
  harmonics without a DC-bias trick.
- **Crispy (MIT)**: **independent Odd and Even controls** (odd = symmetric curve, even =
  rectified/asymmetric component mixed in), plus HP/LP on the *saturator input* to target a
  band.
- **AnalogChannel's Tape mode** (ported Airwindows ToTape): head bump at **68.75 Hz**,
  subtle flutter, bias, soft clip with hysteresis. Its Tube mode chains asymmetric shaper →
  power-factor → hysteresis (Airwindows Tube2).

### What changes in our plan because of this
1. **Ballistics:** GR-domain smoothing (CTAGDRC) + **C¹-continuous GR and release hold**
   (lamb) + **opto R(GR) time constants** (Squeezer) for the Auto/opto behavior.
2. **FF↔FB blend:** use the feedback gain-computer form with `(ratio−1)` (chowdsp) so the knee
   and ratio feel the same across the blend.
3. **EQ coefficients:** evaluate **Ivantsov 2025** vs Vicanek before Milestone 2.
4. **Shelves:** add a Baxandall shelf type (default for LF/HF). HPF/LPF "Bump" = Q 1.0.
5. **Drive:** ADAA in **MinusX mode** with ChowTape-style **pre/de-emphasis tilt**. Separate
   **Odd/Even** control (Crispy/ZLWarm-style polynomial asymmetry) instead of only `Bias`.
6. **Per-section 10 ms crossfade bypass** (AnalogChannel).
7. **Optional "channel variation"**: tiny per-channel L/R tolerance offsets for analog width
   (AnalogChannel). Default off.
8. **Borrowable (MIT/BSD) code:** Airwindows (Density, ButterComp2, Capacitor2, ToTape, Tube2,
   Pressure4), Crispy, Frequalizer (BSD-3), `chowdsp_math` (BSD-3). Everything else is study-only
   unless we go GPL.
