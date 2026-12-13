// chano 1 panel logic. The cut filters and EQ gains are continuous knobs bound to
// float parameters (WebSliderRelay); every other control is a stepped switch
// bound to a choice parameter (WebComboBoxRelay). The relay name is the
// parameter id. Opened in a plain browser (no JUCE backend) the panel runs in
// preview mode with fake meters.
import * as Juce from "./juce/index.js";

const NATIVE = !!window.__CHANO1_NATIVE__;
const PCT = ["0", "25", "50", "75", "100"];

// Continuous knobs. Cut filters store knob travel 0..1 (first 2 % = OFF), exactly as dsp/ChannelStrip.h maps it.
const OFF_ZONE = 0.02;
const lowCutHz = (pos) => (pos < OFF_ZONE ? 0 : 20 * Math.pow(25, pos));
const highCutHz = (pos) => (pos < OFF_ZONE ? 0 : 20000 * Math.pow(0.1, pos));
const hzText = (hz) => (hz <= 0 ? "OFF" : hz < 1000 ? Math.round(hz) + " Hz" : (hz / 1000).toFixed(1) + " kHz");
const dbText = (db) => (Math.abs(db) < 0.05 ? "0.0 dB" : (db > 0 ? "+" : "−") + Math.abs(db).toFixed(1) + " dB");
const cutMarks = (list, posOf) => [[0, "OFF"], ...list.map(([hz, t]) => [posOf(hz), t])];
const CUT = { cont: true, min: 0, max: 1, def: 0, off: OFF_ZONE, step: 0.02, fine: 0.002, snap: 0.001, snapFine: 0.001 };
const GAIN = { cont: true, min: -15, max: 15, def: 0, step: 1, fine: 0.1, snap: 0.5, snapFine: 0.1, text: dbText,
               marks: [[-15, "−15"], [-10, "−10"], [-5, "−5"], [0, "0"], [5, "+5"], [10, "+10"], [15, "+15"]] };

// id -> panel label, engraved positions, default (keep in step with plugin/Params.cpp and dsp/ChannelStrip.h)
const PARAMS = {
  lowCutPos:  { name: "LOW CUT",    full: "Low cut",    ...CUT, text: (v) => hzText(lowCutHz(v)),
                marks: cutMarks([[30, "30"], [60, "60"], [120, "120"], [250, "250"], [500, "500"]], (hz) => Math.log(hz / 20) / Math.log(25)) },
  highCutPos: { name: "HIGH CUT",   full: "High cut",   ...CUT, text: (v) => hzText(highCutHz(v)),
                marks: cutMarks([[12000, "12k"], [8000, "8k"], [5000, "5k"], [3000, "3k"], [2000, "2k"]], (hz) => Math.log(20000 / hz) / Math.log(10)) },
  lowGain:    { name: "LOW",        full: "EQ low",      ...GAIN },
  lowMidGain: { name: "LOW MID",    full: "EQ low mid",  ...GAIN },
  highMidGain:{ name: "HIGH MID",   full: "EQ high mid", ...GAIN },
  highGain:   { name: "HIGH",       full: "EQ high",     ...GAIN },
  drive:      { name: "DRIVE",      full: "Compressor drive",    labels: ["0", "+3", "+6", "+9", "+12"], def: 0 },
  knee:       { name: "KNEE",       full: "Compressor knee",     labels: ["HARD", "FIRM", "TAPE", "SOFT"], def: 2 },
  speed:      { name: "SPEED",      full: "Compressor speed",    labels: ["I", "II", "III", "IV", "V"], def: 2 },
  release:    { name: "RELEASE",    full: "Compressor release",  labels: ["¼", "½", "1", "2", "4", "AUTO"], def: 5 },
  scFilter:   { name: "SC FILTER",  full: "Sidechain filter",    labels: ["OFF", "60", "90", "150"], def: 2 },
  compMix:    { name: "MIX",        full: "Compressor mix",      labels: ["25", "50", "75", "100"], def: 3 },
  character:  { name: "CHARACTER",  full: "Saturation character", labels: ["CLEAN", "TAPE", "TUBE", "IRON"], def: 1 },
  heat:       { name: "HEAT",       full: "Saturation heat",     labels: PCT, def: 1 },
  satLowCut:  { name: "LOW CUT",    full: "Saturation low cut",  labels: ["OFF", "60", "120", "250", "500"], def: 0 },
  satHighCut: { name: "HIGH CUT",   full: "Saturation high cut", labels: ["OFF", "12k", "8k", "5k", "3k"], def: 0 },
  oversample: { name: "OVERSAMPLE", full: "Oversampling",        labels: ["1×", "2×", "4×", "8×"], def: 1 },
  satMix:     { name: "MIX",        full: "Saturation mix",      labels: PCT, def: 4 },
  ceiling:    { name: "CEILING",    full: "Limiter ceiling",     labels: ["0", "−.3", "−1", "−3"], def: 1 },
  softness:   { name: "SOFTNESS",   full: "Limiter softness",    labels: ["HARD", "½", "TAPE", "SOFT"], def: 2 },
  output:     { name: "OUTPUT",     full: "Output trim",         labels: ["−6", "−3", "0", "+3", "+6"], def: 2 },
  meterSource:{ name: "METER",      full: "Meter source",        labels: ["INPUT", "GR", "OUTPUT"], def: 2 },
};
const ROWS = [
  { tag: "FILTER · EQ", ids: ["lowCutPos", "highCutPos", "lowGain", "lowMidGain", "highMidGain", "highGain"] },
  { tag: "COMPRESSOR",  ids: ["drive", "knee", "speed", "release", "scFilter", "compMix"] },
  { tag: "SATURATION",  ids: ["character", "heat", "satLowCut", "satHighCut", "oversample", "satMix"] },
];
const BAY = ["ceiling", "softness", "output"];
const CEIL_DB = [0, -0.3, -1, -3], SOFT_DB = [0, 3, 6, 10], OUT_DB = [-6, -3, 0, 3, 6];

const clamp = (v, lo, hi) => Math.min(hi, Math.max(lo, v));
const el = (tag, cls, text) => { const e = document.createElement(tag); if (cls) e.className = cls; if (text != null) e.textContent = text; return e; };
const dB = (g) => 20 * Math.log10(Math.max(g, 1e-6));

// ---------------------------------------------------------------- parameters
class Param {
  constructor(id) {
    Object.assign(this, PARAMS[id]);
    this.id = id; this.n = this.labels.length; this.index = this.def; this.listeners = [];
    if (NATIVE) {
      this.state = Juce.getComboBoxState(id);
      const sync = () => { this.index = clamp(Math.round(this.state.value * (this.n - 1)), 0, this.n - 1); this.emit(); };
      this.state.valueChangedEvent.addListener(sync);
      this.state.propertiesChangedEvent.addListener(sync);
    }
  }
  set(i) {
    i = clamp(Math.round(i), 0, this.n - 1);
    if (i === this.index) return;
    this.index = i;
    if (NATIVE) {
      this.state.value = i / (this.n - 1);
      window.__JUCE__.backend.emitEvent(this.state.identifier, { eventType: "valueChanged", value: this.state.value });
    }
    this.emit();
  }
  onChange(fn) { this.listeners.push(fn); fn(); }
  emit() { for (const fn of this.listeners) fn(); }
}

// A continuous parameter. `value` is in the parameter's own units (dB, or knob travel for the cuts).
class ContParam {
  constructor(id) {
    Object.assign(this, PARAMS[id]);
    this.id = id; this.value = this.def; this.listeners = [];
    if (NATIVE) {
      this.state = Juce.getSliderState(id);
      const sync = () => { this.value = clamp(this.state.getScaledValue(), this.min, this.max); this.emit(); };
      this.state.valueChangedEvent.addListener(sync);
      this.state.propertiesChangedEvent.addListener(sync);
    }
  }
  // Tell the host a gesture starts / ends, so automation is recorded as one move.
  begin() { if (NATIVE) this.state.sliderDragStarted(); }
  end() { if (NATIVE) this.state.sliderDragEnded(); }
  set(v) {
    v = clamp(v, this.min, this.max);
    if (Math.abs(v - this.value) < 1e-9) return;
    this.value = v;
    if (NATIVE) this.state.setNormalisedValue((v - this.min) / (this.max - this.min));
    this.emit();
  }
  nudge(v) { this.begin(); this.set(v); this.end(); }
  onChange(fn) { this.listeners.push(fn); fn(); }
  emit() { for (const fn of this.listeners) fn(); }
}
const params = Object.fromEntries(Object.keys(PARAMS).map((id) => [id, PARAMS[id].cont ? new ContParam(id) : new Param(id)]));

// ------------------------------------------------------------ stepped switch
function makeSwitch(p, small) {
  const g = small ? { cx: 39, cy: 39, rx: 31, ry: 31 } : { cx: 43, cy: 44, rx: 37, ry: 36 };
  const sw = el("div", "sw" + (small ? " small" : ""));
  sw.tabIndex = 0;
  sw.setAttribute("role", "slider");
  sw.setAttribute("aria-label", p.full);
  sw.setAttribute("aria-valuemin", "0");
  sw.setAttribute("aria-valuemax", String(p.n - 1));
  sw.title = p.full;
  const step = 240 / (p.n - 1);
  const pos = p.labels.map((t, i) => {
    const a = ((-120 + i * step - 90) * Math.PI) / 180;
    const s = el("span", "pos", t);
    s.style.left = g.cx + Math.cos(a) * g.rx + "px";
    s.style.top = g.cy + Math.sin(a) * g.ry + "px";
    s.addEventListener("pointerdown", (e) => { e.stopPropagation(); p.set(i); sw.focus(); });
    sw.appendChild(s);
    return s;
  });
  sw.appendChild(el("div", "knob-shadow"));
  const knob = el("div", "knob");
  knob.append(el("div", "cap"), el("div", "bar"), el("div", "tick"));
  sw.appendChild(knob);

  p.onChange(() => {
    knob.style.transform = `rotate(${-120 + p.index * step}deg)`;
    pos.forEach((s, i) => s.classList.toggle("on", i === p.index));
    sw.setAttribute("aria-valuenow", String(p.index));
    sw.setAttribute("aria-valuetext", p.labels[p.index]);
  });

  // Drag vertically: one step per 24 px (Shift: 48 px).
  let drag = null;
  sw.addEventListener("pointerdown", (e) => { drag = { y: e.clientY, start: p.index }; sw.setPointerCapture(e.pointerId); sw.focus(); });
  sw.addEventListener("pointermove", (e) => {
    if (!drag) return;
    const scale = panelScale * (e.shiftKey ? 48 : 24);
    p.set(drag.start + Math.round((drag.y - e.clientY) / scale));
  });
  const end = () => { drag = null; };
  sw.addEventListener("pointerup", end);
  sw.addEventListener("pointercancel", end);
  sw.addEventListener("dblclick", () => p.set(p.def));
  let wheelAcc = 0;
  sw.addEventListener("wheel", (e) => {
    e.preventDefault();
    wheelAcc += e.deltaY;
    if (Math.abs(wheelAcc) >= 40) { p.set(p.index + (wheelAcc < 0 ? 1 : -1)); wheelAcc = 0; }
  }, { passive: false });
  sw.addEventListener("keydown", (e) => {
    const k = e.key;
    if (k === "ArrowUp" || k === "ArrowRight") p.set(p.index + 1);
    else if (k === "ArrowDown" || k === "ArrowLeft") p.set(p.index - 1);
    else if (k === "Home") p.set(0);
    else if (k === "End") p.set(p.n - 1);
    else return;
    e.preventDefault();
  });
  return sw;
}

// ---------------------------------------------------------- continuous knob
// Same knob, free travel over the same 240 degree sweep. The engraved marks are a
// scale (click one to jump to it); the exact value shows on the name plate while
// the knob is touched.
function makeKnob(p, plate) {
  const g = { cx: 43, cy: 44, rx: 38, ry: 37 };
  const sw = el("div", "sw cont");
  sw.tabIndex = 0;
  sw.setAttribute("role", "slider");
  sw.setAttribute("aria-label", p.full);
  sw.setAttribute("aria-valuemin", String(p.min));
  sw.setAttribute("aria-valuemax", String(p.max));
  sw.title = p.full;
  const norm = (v) => (v - p.min) / (p.max - p.min);
  const marks = p.marks.map(([v, t]) => {
    const a = ((-120 + norm(v) * 240 - 90) * Math.PI) / 180;
    const s = el("span", "pos", t);
    s.style.left = g.cx + Math.cos(a) * g.rx + "px";
    s.style.top = g.cy + Math.sin(a) * g.ry + "px";
    s.addEventListener("pointerdown", (e) => { e.stopPropagation(); p.nudge(v); sw.focus(); flash(); });
    sw.appendChild(s);
    return { v, s };
  });
  sw.appendChild(el("div", "knob-shadow"));
  const knob = el("div", "knob");
  knob.append(el("div", "cap"), el("div", "bar"), el("div", "tick"));
  sw.appendChild(knob);

  // Name plate doubles as the value readout while the knob is hovered, focused or moving.
  let hot = false, flashT = 0;
  const showPlate = () => { const v = hot || flashT; plate.textContent = v ? p.text(p.value) : p.name; plate.classList.toggle("val", !!v); };
  const flash = () => { clearTimeout(flashT); flashT = setTimeout(() => { flashT = 0; showPlate(); }, 1200); showPlate(); };
  const setHot = (h) => { hot = h; showPlate(); };
  sw.addEventListener("pointerenter", () => setHot(true));
  sw.addEventListener("pointerleave", () => { if (!drag) setHot(false); });
  sw.addEventListener("focus", () => setHot(true));
  sw.addEventListener("blur", () => setHot(false));

  const tol = (p.max - p.min) * 0.004;
  p.onChange(() => {
    knob.style.transform = `rotate(${-120 + norm(p.value) * 240}deg)`;
    marks.forEach((m) => m.s.classList.toggle("on", Math.abs(m.v - p.value) <= tol || (m.v === p.min && p.off !== undefined && p.value < p.off)));
    sw.setAttribute("aria-valuenow", String(+p.value.toFixed(3)));
    sw.setAttribute("aria-valuetext", p.text(p.value));
    showPlate();
  });

  // Drag vertically: full travel in 180 px (Shift: fine, 5x slower).
  const snapTo = (v, q) => Math.round(v / q) * q;
  let drag = null;
  sw.addEventListener("pointerdown", (e) => {
    drag = { y: e.clientY, v: p.value };
    sw.setPointerCapture(e.pointerId); sw.focus(); p.begin(); setHot(true);
  });
  sw.addEventListener("pointermove", (e) => {
    if (!drag) return;
    const fine = e.shiftKey;
    const dv = ((drag.y - e.clientY) / (180 * panelScale)) * (p.max - p.min) * (fine ? 0.2 : 1);
    const v = snapTo(clamp(drag.v + dv, p.min, p.max), fine ? p.snapFine : p.snap);
    drag.v += dv; drag.y = e.clientY;           // accumulate unsnapped, so Shift can be pressed mid-drag
    drag.v = clamp(drag.v, p.min, p.max);
    p.set(v);
  });
  const end = (e) => { if (!drag) return; drag = null; p.end(); if (!sw.matches(":hover") && document.activeElement !== sw) setHot(false); flash(); };
  sw.addEventListener("pointerup", end);
  sw.addEventListener("pointercancel", end);
  sw.addEventListener("dblclick", () => { p.nudge(p.def); flash(); });
  let wheelEnd = 0, wheeling = false;
  sw.addEventListener("wheel", (e) => {
    e.preventDefault();
    if (!wheeling) { wheeling = true; p.begin(); }
    clearTimeout(wheelEnd);
    wheelEnd = setTimeout(() => { wheeling = false; p.end(); }, 300);
    const q = e.shiftKey ? p.snapFine : p.snap;
    p.set(snapTo(p.value - (e.deltaY / 600) * (p.max - p.min) * (e.shiftKey ? 0.2 : 1), q / 5));
    flash();
  }, { passive: false });
  sw.addEventListener("keydown", (e) => {
    const k = e.key, d = e.shiftKey ? p.fine : p.step;
    if (k === "ArrowUp" || k === "ArrowRight") p.nudge(snapTo(p.value + d, p.fine));
    else if (k === "ArrowDown" || k === "ArrowLeft") p.nudge(snapTo(p.value - d, p.fine));
    else if (k === "Home") p.nudge(p.min);
    else if (k === "End") p.nudge(p.max);
    else return;
    e.preventDefault();
  });
  return sw;
}

// ------------------------------------------------------------------- layout
const rowsEl = document.getElementById("rows");
for (const row of ROWS) {
  const r = el("div", "row");
  const tag = el("div", "tag");
  tag.append(el("i"), el("span", null, row.tag), el("i"));
  r.appendChild(tag);
  for (const id of row.ids) {
    const cell = el("div", "cell");
    const plate = el("span", "plate", params[id].name);
    cell.append(params[id].cont ? makeKnob(params[id], plate) : makeSwitch(params[id], false), plate);
    r.appendChild(cell);
  }
  rowsEl.appendChild(r);
}
const bayEl = document.getElementById("bay");
for (const id of BAY) {
  const cell = el("div", "bay-cell");
  cell.append(makeSwitch(params[id], true), el("span", "name", params[id].name));
  bayEl.appendChild(cell);
}

// Fit the 1080 x 540 panel to the window.
let panelScale = 1;
const panel = document.getElementById("panel");
function fit() {
  panelScale = Math.min(window.innerWidth / 1080, window.innerHeight / 540) || 1;
  panel.style.transform = `scale(${panelScale})`;
}
window.addEventListener("resize", fit);
fit();
document.addEventListener("contextmenu", (e) => e.preventDefault());

// ------------------------------------------------------------------- bypass
const bypassBtn = document.getElementById("bypass");
let bypassed = false;
const bypassState = NATIVE ? Juce.getToggleState("bypass") : null;
function showBypass() {
  bypassBtn.setAttribute("aria-pressed", String(bypassed));
  panel.classList.toggle("bypassed", bypassed);
}
if (bypassState) bypassState.valueChangedEvent.addListener(() => { bypassed = !!bypassState.getValue(); showBypass(); });
bypassBtn.addEventListener("click", () => {
  bypassed = !bypassed;
  if (bypassState) bypassState.setValue(bypassed);
  showBypass();
});

// -------------------------------------------------------------------- meter
const meterSrc = params.meterSource;
const meterButtons = document.getElementById("meterButtons");
const srcBtns = meterSrc.labels.map((t, i) => {
  const b = el("button", null, t);
  b.type = "button";
  b.addEventListener("click", () => meterSrc.set(i));
  meterButtons.appendChild(b);
  return b;
});
const legend = document.getElementById("legend"), unit = document.getElementById("unit");
const scaleL = document.getElementById("scaleL"), scaleR = document.getElementById("scaleR"), redZone = document.getElementById("redZone");
meterSrc.onChange(() => {
  srcBtns.forEach((b, i) => { b.classList.toggle("on", i === meterSrc.index); b.setAttribute("aria-pressed", String(i === meterSrc.index)); });
  const gr = meterSrc.index === 1;
  legend.textContent = meterSrc.labels[meterSrc.index];
  unit.textContent = gr ? "dB" : "dBFS";
  scaleL.textContent = gr ? "20" : "−20";
  scaleR.textContent = "0";
  scaleR.classList.toggle("red", !gr);
  redZone.style.display = gr ? "none" : "";
});

const latest = { in: 0, out: 0, gr: 0, shaved: 0 };
let tapeUntil = 0, clipUntil = 0;
if (NATIVE) {
  window.__JUCE__.backend.addEventListener("meters", (m) => {
    latest.in = m.in; latest.out = m.out; latest.gr = m.gr; latest.shaved = m.shaved;
    const now = performance.now();
    if (m.shaved > 0.1) tapeUntil = now + 300;
    if (m.clip) clipUntil = now + 2000;
  });
}

const needle = document.getElementById("needle"), readout = document.getElementById("readout");
const lampTape = document.getElementById("lampTape"), lampClip = document.getElementById("lampClip");
const shavedEl = document.getElementById("shaved"), dot = document.getElementById("dot");
const curve = document.getElementById("curve"), ceilLine = document.getElementById("ceilLine"), ceilLabel = document.querySelector(".screen .ceil");
lampClip.addEventListener("click", () => { clipUntil = 0; });

// Limiter curve screen: x = input amplitude 0..1.6, y = output amplitude 0..1.1
const sx = (v) => 8 + (clamp(v, 0, 1.6) / 1.6) * 220, sy = (v) => 58 - (clamp(v, 0, 1.1) / 1.1) * 50;
let ceilG = 1, kneeG = 1;
const limit = (x) => {
  if (x <= kneeG) return x;
  const span = ceilG - kneeG;
  return span > 1e-6 ? kneeG + span * Math.tanh((x - kneeG) / span) : ceilG;
};
function drawCurve() {
  ceilG = Math.pow(10, CEIL_DB[params.ceiling.index] / 20);
  kneeG = ceilG * Math.pow(10, -SOFT_DB[params.softness.index] / 20);
  let d = "";
  for (let i = 0; i <= 64; ++i) { const x = (1.6 * i) / 64; d += (i ? "L" : "M") + sx(x).toFixed(1) + " " + sy(limit(x)).toFixed(1); }
  curve.setAttribute("d", d);
  const y = sy(ceilG).toFixed(1);
  ceilLine.setAttribute("d", `M8 ${y}H228`);
  ceilLabel.style.top = Math.round(sy(ceilG) + 3) + "px";
}
params.ceiling.onChange(drawCurve);
params.softness.onChange(drawCurve);

// Needle ballistics and lamps, once per animation frame.
let shown = -60, shavedShown = 0, lastT = performance.now();
function frame(t) {
  const dt = Math.min(0.1, (t - lastT) / 1000); lastT = t;
  if (!NATIVE) { // preview: something to look at
    const w = 0.5 + 0.5 * Math.sin(t / 700) * Math.sin(t / 2300);
    latest.in = 0.12 + 0.6 * w; latest.gr = -9 * w; latest.shaved = Math.max(0, 2.2 * w - 0.9);
    latest.out = Math.min(ceilG, 0.25 + 0.8 * w);
    if (latest.shaved > 0.1) tapeUntil = t + 300;
  }
  const src = meterSrc.index;
  const target = src === 0 ? dB(latest.in) : src === 2 ? dB(latest.out) : latest.gr;
  const tau = src === 1 ? 0.05 : target > shown ? 0.03 : 0.3;   // fast up, VU-like fall
  shown += (target - shown) * (1 - Math.exp(-dt / tau));
  const pos = src === 1 ? 1 + shown / 20 : (shown + 20) / 20;
  needle.style.transform = `rotate(${-120 + 240 * clamp(pos, 0, 1)}deg)`;
  readout.textContent = shown < -59 ? "−∞" : (shown < -0.05 ? "−" : "") + Math.abs(shown).toFixed(1);

  lampTape.classList.toggle("on", t < tapeUntil);
  const clipping = t < clipUntil;
  lampClip.classList.toggle("on", clipping);
  shavedShown += (latest.shaved - shavedShown) * (1 - Math.exp(-dt / (latest.shaved > shavedShown ? 0.02 : 0.4)));
  shavedEl.textContent = (shavedShown > 0.05 ? "−" : "") + shavedShown.toFixed(1) + " dB shaved";
  shavedEl.classList.toggle("hot", clipping);

  // Operating point: output level before the trim, pushed back up by what the limiter shaved.
  const outPre = latest.out / Math.pow(10, OUT_DB[params.output.index] / 20);
  const xin = outPre * Math.pow(10, latest.shaved / 20);
  dot.setAttribute("cx", sx(xin).toFixed(1));
  dot.setAttribute("cy", sy(limit(xin)).toFixed(1));
  requestAnimationFrame(frame);
}
requestAnimationFrame(frame);
