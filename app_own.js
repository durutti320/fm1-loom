// SPDX-License-Identifier: MPL-2.0
// LOOM-8's own part of fm1-base's emulator page (base/web/emu/index.html; fm1-base's build loads it as app_own.js
// beside the emulator's parts, when the emulator is switched on). It works through the page's own names (KEYMAP,
// holdDown, turn, knobs, buttons, shortcuts, controls, node): the projects saved by the earlier page, what each
// control does on hover, and LOOM-8's computer keys: Space PLAY, Enter REC, / SEQ, as everywhere on the page, not
// only on the panel. A control reached with Tab keeps Space and Enter for itself (it presses that control); one
// clicked with the mouse or a finger does not, so Space stays PLAY after playing the panel with the mouse.

// the projects the page kept before it was fm1-base's (its own key), moved to fm1-base's page's key once
const OLD_STORE = "xy-emu-store", STORE = "loom-emu-store";
function moveStore() {
  try {
    const old = localStorage.getItem(OLD_STORE);
    if (old === null) return;
    if (localStorage.getItem(STORE) === null) localStorage.setItem(STORE, old);
    localStorage.removeItem(OLD_STORE);
  } catch { /* private window: nothing kept */ }
}

// PIPTONE's own names for the buttons and knobs (SPROUT: app/piptone.c), printed on the panel under the FM-1's while
// PIPTONE is the one on the screen, as a paper overlay would have them, and said on hover and to a screen reader
const PIP = { FX: ["piano", "Piano; again: music box"], SEL: ["organ", "Organ; again: accordion"], ENV: ["flute", "Flute; again: clarinet"],
  LFO: ["strings", "Strings; again: trumpet"], EDIT: ["guitar", "Guitar; again: bells"], GLO: ["robot", "Robot; again: frog"],
  HOME: ["tunes", "Tunes: any key plays the next note"], SAVE: ["listen", "The tune plays by itself"], ARP: ["chords", "One-finger chords on the low keys"],
  SEQ: ["fill", "A drum fill while held"], PLAY: ["beat", "The beat on and off"], REC: ["record", "Record a tune of your own"],
  "OCT-": ["", "Lower; with the tunes on, the tune before"], "OCT+": ["", "Higher; with the tunes on, the next tune"],
  SELECT: ["speed", "How fast"], ALGORITHM: ["beat", "Which beat"], PRESETS: ["sound", "Which sound, all twelve"],
  KNOB1: ["bright", "The sound: dark to bright"], KNOB2: ["long", "The sound: short to long"], KNOB3: ["wobble", "The sound: still to wobbly"],
  KNOB4: ["echo", "The sound: dry to echoing"], MASTER: ["", "Volume"] };
let pipOn = null;
function overlay() {
  const ink = "#f0c987";
  for (const [n, b] of Object.entries(buttons)) {
    if (!PIP[n] || !PIP[n][0]) continue;
    const r = b.g.querySelector("rect"), x = +r.getAttribute("x") + r.getAttribute("width") / 2, y = +r.getAttribute("y");
    b.own = [...b.g.querySelectorAll("text")].map((t) => [t, +t.getAttribute("y")]);
    b.pip = panel.text(b.g, x, y + 41, PIP[n][0], 13.5, ink, 700);
  }
  for (const [n, k] of Object.entries(knobs)) if (PIP[n] && PIP[n][0]) k.pip = panel.text(k.g, k.x, k.y + k.r + 23, PIP[n][0], 15, ink, 700);
  captions();
}
function captions() {
  for (const k of Object.values(knobs)) {
    if (!k.pip) continue;
    k.pip.setAttribute("y", upright ? k.y + 40 * k.r / TALL_R : k.y + k.r + 23);
    k.pip.setAttribute("font-size", upright ? 15.5 * k.r / TALL_R : 15);
  }
}
// which world is on the screen: PIPTONE's cream body (piptone.c PT_BODY) in its top left corner
function world() {
  const at = (2 * 240 + 2) * 4, [r, g, b] = img.data.subarray(at, at + 3), on = Math.abs(r - 247) < 5 && Math.abs(g - 231) < 5 && Math.abs(b - 206) < 5;
  if (on === pipOn) return;
  pipOn = on;
  for (const c of [...Object.values(buttons), ...Object.values(knobs)]) {
    if (c.pip) c.pip.style.display = on ? "" : "none";
    for (const [t, y] of c.own || []) t.setAttribute("y", on ? y - 9 : y);
  }
  tips();
}

// ---- a phone held upright. The FM-1 is wide, and upright a phone showed two thirds of it. There the same panel is laid
// out tall: the screen between the knobs, the buttons seven to a row, the keys in two rows, the high ones over the low.
// Only places and sizes change: the drawings, the targets over them and what they do stay the page's own, and turned
// sideways it is the FM-1's panel again.
const UPRIGHT = matchMedia("(orientation: portrait) and (max-width: 560px)"), TW = 560, KEYS_Y = 558, TALL_R = 21.5;
const SIDES = [["MASTER", "SELECT", "PRESETS", "ALGORITHM"], ["KNOB1", "KNOB2", "KNOB3", "KNOB4"]];
const GRID = [["OCT+", ...ROW1], ["OCT-", ...ROW2]];
const undo = [];                         // puts back what the tall layout changed
let upright = 0;                         // the width it was laid out for; 0: the FM-1's own layout
function set(e, attrs) {
  for (const [a, v] of Object.entries(attrs)) {
    const old = e.getAttribute(a);
    undo.push(() => (old === null ? e.removeAttribute(a) : e.setAttribute(a, old)));
    e.setAttribute(a, v);
  }
}
function look(e, style) {
  const old = e.style.cssText;
  undo.push(() => { e.style.cssText = old; });
  Object.assign(e.style, style);
}
function lay() {
  if (UPRIGHT.matches ? upright === device.clientWidth : !upright) return;   // (a browser's bars coming and going: nothing)
  while (undo.length) undo.pop()();
  device.classList.toggle("upright", UPRIGHT.matches);
  upright = UPRIGHT.matches ? device.clientWidth : 0;
  if (upright) tall();
  captions();
}
function tall() {
  // as tall as what the phone shows under the heading, within reason: the keys take what is left
  const room = (innerHeight - device.getBoundingClientRect().top - scrollY - 8) * TW / upright;
  const H = Math.round(Math.min(1080, Math.max(900, room)));
  const box = (x, y, w, h) => ({ left: `${x * 100 / TW}%`, top: `${y * 100 / H}%`, width: `${w * 100 / TW}%`, height: `${h * 100 / H}%` });
  look(device, { aspectRatio: `${TW} / ${H}` });
  set(svg, { viewBox: `0 0 ${TW} ${H}` });
  for (const r of svg.querySelectorAll(":scope > rect")) look(r, { display: "none" });
  const back = panel.el("g", {}, svg);
  svg.prepend(back);
  undo.push(() => back.remove());
  for (const [x, y, width, height, rx, fill] of [[4, 4, TW - 8, H - 8, 36, "#3a3d42"], [94, 18, 372, 372, 30, "#111214"],
    [10, 400, TW - 20, 148, 20, "#26282c"], [10, KEYS_Y, TW - 20, H - KEYS_Y - 14, 20, "#26282c"]])
    panel.el("rect", { x, y, width, height, rx, fill }, back);
  look(screenEl, box(108, 32, 344, 344));
  SIDES.forEach((names, side) => names.forEach((n, i) => {
    const k = knobs[n], x = side ? TW - 49 : 49, y = 61 + 93 * i, s = TALL_R / k.r;
    set(k.g, { transform: `translate(${x - s * k.x} ${y - s * k.y}) scale(${s})` });
    set(k.g.querySelector("text"), { "font-size": 13 / s, y: k.y - 30 / s });
    look(k.hit, box(x - 45, y - 46, 90, 92));
  }));
  GRID.forEach((names, row) => names.forEach((n, i) => {
    const b = buttons[n], r = b.g.querySelector("rect"), rx = +r.getAttribute("x"), ry = +r.getAttribute("y"), s = 1.25;
    const x = 17 + 75.7 * i, y = 409 + 69 * row;
    if (n.startsWith("OCT")) { set(r, { width: 54, height: 48 }); set(b.g.querySelector("text"), { x: rx + 27, y: ry + 29 }); }
    set(b.g, { transform: `translate(${x - s * rx} ${y - s * ry}) scale(${s})` });
    look(b.hit, box(x - 4, y - 4, 75.7, 68));
  }));
  const pitch = 62, kw = 48, rowH = (H - 22 - KEYS_Y) / 2, black = rowH * 0.34, white = rowH - black - 16;
  const key = (k, x, y, h) => {          // (x: the key's middle; its target is as wide as the pitch, so a finger never falls between)
    set(keys[k].g.querySelector("rect"), { x: x - kw / 2, y, width: kw, height: h, rx: kw / 2 });
    look(keys[k].hit, box(x - pitch / 2, y - 4, pitch, h + 8));
  };
  WHITE_K.forEach((k, i) => key(k, 20 + pitch * (i % 8 + 0.5), KEYS_Y + (i < 8 ? rowH : 0) + black + 16, white));
  BLACK_K.forEach((k) => { const i = WHITE_K.filter((w) => w < k).length - 1; key(k, 20 + pitch * (i % 8 + 1), KEYS_Y + (i < 8 ? rowH : 0) + 8, black); });
}
lay();
UPRIGHT.addEventListener("change", lay);
addEventListener("resize", lay);

// an iPhone's silent switch mutes what a page plays; this page is an instrument, so it asks to be heard (where it can)
try { if (navigator.audioSession) navigator.audioSession.type = "playback"; } catch { /* not in this browser */ }

// what each control does, on hover and for a screen reader (the Buttons list below the panel says the same)
const TIP = { FX: "Sends and effects", SEL: "The page's list: copy, paste, weave, presets", ENV: "Envelope and filter",
  LFO: "LFO", EDIT: "The sound", GLO: "Mix, master and setup", HOME: "Arrange; held, the shift key", SAVE: "Save",
  ARP: "Players: arp, strum, hold", SEQ: "Steps; held, play the notes a step takes", PLAY: "Start / stop",
  REC: "Held: record; stopped, a tap: step record", "OCT-": "An octave down", "OCT+": "An octave up", SELECT: "Page",
  ALGORITHM: "Track", PRESETS: "Next sound", MASTER: "Volume" };
const HOW = {};                          // (how a knob turns, as the page first says it)
function tips() {
  const say = (n) => (pipOn && PIP[n] ? PIP[n][1] : TIP[n]);
  for (const [n, b] of Object.entries(buttons)) if (say(n)) { b.hit.title = say(n); b.hit.setAttribute("aria-description", say(n)); }
  for (const [n, k] of Object.entries(knobs)) {
    if (!say(n) || n === "MASTER") continue;
    HOW[n] ??= k.hit.getAttribute("aria-description") || "";
    k.hit.title = say(n);
    k.hit.setAttribute("aria-description", HOW[n] ? `${say(n)}. ${HOW[n]}` : say(n));
  }
}

// the computer's keys: fm1-base's map (white keys Q-I, A-K; black keys 1-0, -; Esc HOME; Z / X octave) and LOOM-8's
const KNOB_KEYS = new Set(["ArrowUp", "ArrowDown", "ArrowLeft", "ArrowRight", "PageUp", "PageDown", "Home", "End"]);
function keyboard() {
  const map = { ...KEYMAP, Space: { btn: BTN.PLAY }, Enter: { btn: BTN.REC }, Slash: { btn: BTN.SEQ } };
  let clicked = null;                    // the control the mouse or a finger last gave the focus to
  controls.addEventListener("pointerdown", (e) => { clicked = e.target.closest(".hit"); }, true);
  addEventListener("keydown", (e) => { if (e.key === "Tab") clicked = null; }, true);
  addEventListener("keydown", (e) => {
    if (!node || !shortcuts.checked || e.metaKey || e.ctrlKey || e.altKey) return;
    const t = e.target;
    if (t !== document.body && t !== document.documentElement && !controls.contains(t)) return;   // the page's fields
    const hit = t.closest ? t.closest(".hit") : null;
    if (hit && hit.classList.contains("knob") && KNOB_KEYS.has(e.key)) return;   // a knob turns with its keys
    if (hit && hit !== clicked && (e.key === " " || e.key === "Enter")) return;   // reached with Tab: presses it
    if (e.code === "ArrowUp" || e.code === "ArrowDown") {
      turn(knobs.SELECT, e.code === "ArrowUp" ? 1 : -1);
      e.preventDefault(); e.stopPropagation();
      return;
    }
    const m = map[e.code];
    if (!m) return;
    e.preventDefault(); e.stopPropagation();
    if (!e.repeat) holdDown("k" + e.code, m.key !== undefined ? "key" : "btn", m.key !== undefined ? m.key : m.btn);
  }, true);
}

screenEl.setAttribute("aria-label", "The FM-1's screen");   // (PIPTONE, the garden and SMALL AXE don't speak: page.html hides the box)

export function attach() {
  moveStore();
  tips();
  keyboard();
  overlay();
  world();
  setInterval(world, 200);
}
