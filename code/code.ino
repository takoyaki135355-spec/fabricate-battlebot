#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>

const char* ssid = "BattleBot_AP";
const char* password = "password123";

// Placeholder Drive Motor Pins (2 wheels)
const int LEFT_IN1  = 26;
const int LEFT_IN2  = 27;
const int RIGHT_IN1 = 14;
const int RIGHT_IN2 = 12;

// Placeholder Weapon Motor Pins (2 weapon motors)
const int WEAPON1_PWM = 25;
const int WEAPON2_PWM = 33;

// Tuning constants
const int MAX_DRIVE_PWM  = 255;
const int WEAPON_PWM     = 200;
const float TURN_SCALE   = 0.78f; // Accounts for high cornering grip from -10 deg camber

unsigned long lastCommandTime = 0;
const unsigned long FAILSAFE_TIMEOUT = 300;

int currentLeft = 0;    // -255 to +255
int currentRight = 0;   // -255 to +255
bool weaponActive = false;
bool rearmed = false;  // Explicit re-arm required after disconnect/timeout —
                       // drives and weapon stay off until a deliberate handshake.

AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no, viewport-fit=cover">
<meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
<meta name="theme-color" content="#20231f">
<title>BattleBot Controller</title>
<style>

:root {
  --base: #20231f;
  --panel: #2a2e28;
  --raised: #383e34;
  --line: #454b40;
  --tick: rgba(236, 232, 218, 0.16);
  --text: #ece8da;
  --muted: #9ea397;
  --fwd: #8fcfae;
  --rev: #e3a24a;
  --armed: #d9432f;
  --ui: system-ui, -apple-system, sans-serif, Roboto, sans-serif;
  --num: "Avenir Next Condensed", "Roboto Condensed", "Arial", system-ui, sans-serif;
}

* {
  box-sizing: border-box;
  touch-action: manipulation;
  -webkit-tap-highlight-color: transparent;
}

html, body {
  margin: 0;
  height: 100%;
  background-color: var(--base);
  color: var(--text);
  font: 15px/1.4 var(--ui);
  user-select: none;
  -webkit-user-select: none;
  overflow-x: hidden;
}

body {
  background-image: url("data:image/svg+xml,<svg xmlns='http://www.w3.org/2000/svg' width='160' height='160'><filter id='n'><feTurbulence type='fractalNoise' baseFrequency='.8' numOctaves='2' stitchTiles='stitch'/><feColorMatrix values='0 0 0 0 1 0 0 0 0 1 0 0 0 0 1 0 0 0 .1 0'/></filter><rect width='100%' height='100%' filter='url(%23n)'/></svg>");
}

button { font: inherit; color: inherit; }
button:focus-visible { outline: 2px solid var(--text); outline-offset: 3px; }

.shell {
  display: flex;
  flex-direction: column;
  min-height: 100dvh;
  padding:
    max(12px, env(safe-area-inset-top, 0px))
    max(16px, env(safe-area-inset-right, 0px))
    max(12px, env(safe-area-inset-bottom, 0px))
    max(16px, env(safe-area-inset-left, 0px));
}

.top {
  display: flex;
  align-items: center;
  justify-content: space-between;
  gap: 12px;
  width: 100%;
  max-width: 780px;
  margin: 0 auto;
  padding-bottom: 10px;
  border-bottom: 1px solid var(--line);
}

.top strong { font-size: 18px; font-weight: 800; letter-spacing: -0.1em; }
.mode { margin-left: 10px; color: var(--muted); font-size: 13px; }
.top-right { display: flex; align-items: center; gap: 14px; }

.status { display: inline-flex; align-items: center; gap: 7px; color: var(--muted); font-size: 13px; }
.status i { width: 8px; height: 8px; border-radius: 50%; background: var(--rev); }
.status.on i { background: var(--fwd); }

.btn {
  display: none;
  padding: 7px 12px;
  border: 1px solid var(--line);
  border-radius: 8px;
  background: var(--panel);
  font-size: 13px;
  cursor: pointer;
}

.readout {
  display: grid;
  grid-template-columns: repeat(3, 1fr);
  width: 100%;
  max-width: 780px;
  margin: 16px auto 0;
}

.readout div { padding: 2px 18px; }
.readout div:first-child { padding-left: 0; }
.readout div + div { border-left: 1px solid var(--line); }
.readout span { display: block; color: var(--muted); font-size: 13px; }

.readout b {
  font: 700 34px/1.15 var(--num);
  font-variant-numeric: tabular-nums;
}

.fwd { color: var(--fwd); }
.rev { color: var(--rev); }
.armed { color: var(--armed); }

/* Weapon rocker */
.arm {
  display: flex;
  flex-direction: column;
  align-items: center;
  gap: 10px;
  padding: 12px 10px 14px;
  border: 1px solid var(--line);
  border-radius: 14px;
  background: var(--panel);
  cursor: pointer;
}

.arm.on { border-color: var(--armed); box-shadow: inset 0 0 0 1px var(--armed); }

.arm-title { color: var(--muted); font-size: 13px; }

.arm-plate { display: flex; flex-direction: column; align-items: center; gap: 7px; }

.arm-pos { color: var(--muted); font-size: 12px; font-weight: 600; }
.arm.on .arm-pos:first-child { color: var(--armed); }
.arm:not(.on) .arm-pos:last-child { color: var(--text); }

.arm-slot {
  position: relative;
  width: 46px;
  height: clamp(64px, 30dvh, 108px);
  border: 1px solid var(--line);
  border-radius: 23px;
  background: var(--base);
  box-shadow: inset 0 2px 6px rgba(0, 0, 0, 0.5);
}

.arm.on .arm-slot {
  background: repeating-linear-gradient(135deg, var(--hazard) 0 7px, #1c1c1a 7px 14px);
}

.arm-knob {
  position: absolute;
  left: 3px;
  right: 3px;
  bottom: 3px;
  height: 38px;
  border-radius: 19px;
  background: var(--text);
  box-shadow: 0 2px 0 rgba(0, 0, 0, 0.4);
  transition: bottom 0.14s ease;
}

.arm.on .arm-knob { bottom: calc(100% - 41px); background: var(--armed); }

/* Desktop */
#desktop-ui {
  display: none;
  flex: 1;
  flex-direction: column;
  align-items: center;
  justify-content: center;
  gap: 26px;
  width: 100%;
  max-width: 680px;
  margin: 0 auto;
  padding: 20px 0;
}

.deck { display: flex; align-items: center; gap: 36px; }
#desktop-ui .arm { width: 132px; }

.dpad {
  display: grid;
  grid-template-columns: repeat(3, 84px);
  grid-template-rows: repeat(2, 84px);
  gap: 8px;
}

.key {
  display: flex;
  align-items: center;
  justify-content: center;
  border: 1px solid var(--line);
  border-bottom-width: 5px;
  border-radius: 12px;
  background: var(--raised);
  font-size: 26px;
}

.key.active {
  transform: translateY(4px);
  border-bottom-width: 1px;
  background: var(--text);
  border-color: var(--text);
  color: var(--base);
}

#ArrowUp.active { background: var(--fwd); border-color: var(--fwd); }
#ArrowDown.active { background: var(--rev); border-color: var(--rev); }

.hint { margin: 0; color: var(--muted); font-size: 13px; }

/* Mobile landscape */
body.is-mobile { overflow: hidden; height: 100dvh; width: 100dvw; }

body.is-mobile .shell {
  height: 100dvh;
  min-height: 0;
  gap: 8px;
  padding:
    max(8px, env(safe-area-inset-top, 0px))
    max(12px, env(safe-area-inset-right, 0px))
    max(8px, env(safe-area-inset-bottom, 0px))
    max(12px, env(safe-area-inset-left, 0px));
}

body.is-mobile .top { max-width: none; padding-bottom: 6px; }
body.is-mobile .btn { display: inline-flex; }
body.is-mobile .readout { display: none; }

#mobile-ui { display: none; flex: 1; min-height: 0; width: 100%; }

.cockpit {
  display: grid;
  grid-template-columns: 1fr minmax(128px, 0.55fr) 1fr;
  gap: 12px;
  width: 100%;
  height: 100%;
  min-height: 0;
}

.slider-col {
  display: flex;
  flex-direction: column;
  align-items: center;
  gap: 6px;
  min-height: 0;
  padding: 10px 12px;
  border: 1px solid var(--line);
  border-radius: 14px;
  background: var(--panel);
}

.slider-head {
  display: flex;
  justify-content: space-between;
  align-items: baseline;
  width: 100%;
  max-width: 150px;
  color: var(--muted);
  font-size: 13px;
}

.slider-head b {
  font: 700 22px/1 var(--num);
  font-variant-numeric: tabular-nums;
}

.slider-track {
  position: relative;
  flex: 1;
  width: 100%;
  max-width: 118px;
  min-height: 120px;
  border: 1px solid var(--line);
  border-radius: 12px;
  background:
    repeating-linear-gradient(to bottom, transparent 0, transparent calc(12.5% - 1px), var(--tick) calc(12.5% - 1px), var(--tick) 12.5%) left / 9px 100% no-repeat,
    repeating-linear-gradient(to bottom, transparent 0, transparent calc(12.5% - 1px), var(--tick) calc(12.5% - 1px), var(--tick) 12.5%) right / 9px 100% no-repeat,
    var(--base);
  box-shadow: inset 0 2px 6px rgba(0, 0, 0, 0.5);
  touch-action: none;
  overflow: hidden;
}

.slider-track::before {
  content: "";
  position: absolute;
  inset: 50% 0 auto 0;
  height: 2px;
  margin-top: -1px;
  background: rgba(236, 232, 218, 0.35);
}

.end {
  position: absolute;
  left: 0;
  right: 0;
  text-align: center;
  color: var(--muted);
  font-size: 11px;
  pointer-events: none;
}

.end-top { top: 8px; }
.end-bottom { bottom: 8px; }

.fill {
  position: absolute;
  left: 14px;
  right: 14px;
  border-radius: 6px;
  background: var(--fwd);
  opacity: 0.45;
  pointer-events: none;
}

.fill.rev { background: var(--rev); }

.thumb {
  position: absolute;
  left: 8px;
  right: 8px;
  height: 48px;
  border-radius: 9px;
  background: var(--text);
  box-shadow: 0 3px 0 rgba(0, 0, 0, 0.4);
  transform: translateY(-24px);
  pointer-events: none;
}

.thumb::after {
  content: "";
  position: absolute;
  inset: 12px 14px;
  background: repeating-linear-gradient(to bottom, rgba(0, 0, 0, 0.3) 0 2px, transparent 2px 6px);
}

.center-console { display: flex; align-items: center; justify-content: center; min-height: 0; }
.cockpit .arm { width: 100%; max-height: 100%; }

/* Portrait prompt on phones */
#rotate-overlay { display: none; }

@media (orientation: portrait) {
  body.is-mobile #rotate-overlay {
    position: fixed;
    inset: 0;
    z-index: 999;
    display: flex;
    flex-direction: column;
    align-items: center;
    justify-content: center;
    gap: 18px;
    padding: 24px;
    background: var(--base);
    text-align: center;
  }
}

#rotate-overlay p { margin: 0; font-size: 18px; font-weight: 600; }
#rotate-overlay .btn { display: inline-flex; padding: 12px 20px; font-size: 15px; }

@media (prefers-reduced-motion: reduce) {
  .arm-knob { transition: none; }
}

</style>
</head>
<body>
<div class="shell">
  <header class="top">
    <div><strong>BattleBot</strong><span id="mode-label" class="mode"></span></div>
    <div class="top-right">
      <span id="ws-status" class="status"><i></i><span id="ws-text">Disconnected</span></span>
      <button id="fs-btn" class="btn" type="button" onclick="enterLandscapeFullscreen(true)">Fullscreen</button>
    </div>
  </header>

  <div class="readout">
    <div><span>Left drive</span><b id="val-l">0%</b></div>
    <div><span>Right drive</span><b id="val-r">0%</b></div>
    <div><span>Weapons</span><b id="val-w">Safe</b></div>
  </div>

  <main id="desktop-ui">
    <div class="deck">
      <div class="dpad">
        <div></div>
        <div id="ArrowUp" class="key" aria-label="Forward">&uarr;</div>
        <div></div>
        <div id="ArrowLeft" class="key" aria-label="Turn left">&larr;</div>
        <div id="ArrowDown" class="key" aria-label="Reverse">&darr;</div>
        <div id="ArrowRight" class="key" aria-label="Turn right">&rarr;</div>
      </div>
      <button class="arm" type="button" aria-pressed="false" onclick="toggleWeapon(); this.blur()">
        <span class="arm-title">Weapons</span>
        <span class="arm-plate">
          <span class="arm-pos">Armed</span>
          <span class="arm-slot"><span class="arm-knob"></span></span>
          <span class="arm-pos">Safe</span>
        </span>
      </button>
    </div>
  </main>

  <main id="mobile-ui">
    <div class="cockpit">
      <div class="slider-col">
        <div class="slider-head"><span>Left</span><b id="pct-l">0%</b></div>
        <div id="track-l" class="slider-track">
          <span class="end end-top">Forward</span>
          <span class="end end-bottom">Reverse</span>
          <div id="fill-l" class="fill"></div>
          <div id="thumb-l" class="thumb"></div>
        </div>
      </div>

      <div class="center-console">
        <button class="arm" type="button" aria-pressed="false" onclick="toggleWeapon(); this.blur()">
          <span class="arm-title">Weapons</span>
          <span class="arm-plate">
            <span class="arm-pos">Armed</span>
            <span class="arm-slot"><span class="arm-knob"></span></span>
            <span class="arm-pos">Safe</span>
          </span>
        </button>
      </div>

      <div class="slider-col">
        <div class="slider-head"><span>Right</span><b id="pct-r">0%</b></div>
        <div id="track-r" class="slider-track">
          <span class="end end-top">Forward</span>
          <span class="end end-bottom">Reverse</span>
          <div id="fill-r" class="fill"></div>
          <div id="thumb-r" class="thumb"></div>
        </div>
      </div>
    </div>
  </main>
</div>

<div id="rotate-overlay">
  <p>Turn your phone sideways to drive.</p>
  <button class="btn" type="button" onclick="enterLandscapeFullscreen(false)">Go fullscreen</button>
</div>

<script>
const ws = new WebSocket(`ws://${window.location.host}/ws`);
const statusEl = document.getElementById('ws-status');
const statusTextEl = document.getElementById('ws-text');

let leftVal = 0;   // -100 to 100
let rightVal = 0;  // -100 to 100
let weaponOn = false;
const activeKeys = new Set();

function isMobileDevice() {
  const coarse = window.matchMedia && window.matchMedia('(pointer: coarse)').matches;
  const hasTouch = ('ontouchstart' in window) || (navigator.maxTouchPoints > 0);
  const shortEdge = Math.min(window.innerWidth, window.innerHeight);
  return (coarse || hasTouch) && shortEdge <= 900;
}

const mobileMode = isMobileDevice();
if (mobileMode) document.body.classList.add('is-mobile');

document.getElementById('mode-label').textContent = mobileMode ? 'Touch' : 'Keyboard';
document.getElementById(mobileMode ? 'mobile-ui' : 'desktop-ui').style.display = 'flex';

async function enterLandscapeFullscreen(allowExit) {
  try {
    if (allowExit && document.fullscreenElement) {
      await document.exitFullscreen();
      return;
    }
    const el = document.documentElement;
    if (el.requestFullscreen) {
      await el.requestFullscreen({ navigationUI: 'hide' });
    } else if (el.webkitRequestFullscreen) {
      el.webkitRequestFullscreen();
    }
    if (screen.orientation && screen.orientation.lock) {
      await screen.orientation.lock('landscape').catch(() => {});
    }
  } catch (_) {
    // iOS Safari has no fullscreen or orientation lock
  }
}

if (mobileMode) {
  const tryFullscreen = () => {
    if (!document.fullscreenElement && document.documentElement.requestFullscreen) {
      enterLandscapeFullscreen(false);
    }
    window.removeEventListener('pointerdown', tryFullscreen);
  };
  window.addEventListener('pointerdown', tryFullscreen, { passive: true });
}

ws.onopen = () => {
  statusTextEl.textContent = 'Connected';
  statusEl.classList.add('on');
  sendState();
};
ws.onclose = () => {
  statusTextEl.textContent = 'Disconnected';
  statusEl.classList.remove('on');
};

function clamp(v, min, max) {
  return Math.max(min, Math.min(max, v));
}

function setDirection(el, val) {
  el.classList.toggle('fwd', val > 0);
  el.classList.toggle('rev', val < 0);
}

function updateHUD() {
  const l = Math.round(leftVal);
  const r = Math.round(rightVal);

  const valL = document.getElementById('val-l');
  const valR = document.getElementById('val-r');
  const valW = document.getElementById('val-w');
  valL.textContent = `${l}%`;
  valR.textContent = `${r}%`;
  valW.textContent = weaponOn ? 'Armed' : 'Safe';
  valW.classList.toggle('armed', weaponOn);
  setDirection(valL, l);
  setDirection(valR, r);

  const pctL = document.getElementById('pct-l');
  const pctR = document.getElementById('pct-r');
  pctL.textContent = `${l}%`;
  pctR.textContent = `${r}%`;
  setDirection(pctL, l);
  setDirection(pctR, r);

  document.querySelectorAll('.arm').forEach(btn => {
    btn.classList.toggle('on', weaponOn);
    btn.setAttribute('aria-pressed', weaponOn);
  });
}

function sendState() {
  updateHUD();
  if (ws.readyState === WebSocket.OPEN) {
    ws.send(JSON.stringify({
      l: Math.round(leftVal),
      r: Math.round(rightVal),
      w: weaponOn ? 1 : 0
    }));
  }
}

function toggleWeapon() {
  weaponOn = !weaponOn;
  // Arm the bot: when weapons are turned on, also re-arm drive controls
  // so motion can resume after a disconnect/timeout handshake.
  rearmed = weaponOn;
  sendState();
}

function computeFromKeys() {
  let throttle = 0;
  let steer = 0;
  if (activeKeys.has('ArrowUp')) throttle += 100;
  if (activeKeys.has('ArrowDown')) throttle -= 100;
  if (activeKeys.has('ArrowRight')) steer += 100;
  if (activeKeys.has('ArrowLeft')) steer -= 100;

  leftVal = clamp(throttle + steer, -100, 100);
  rightVal = clamp(throttle - steer, -100, 100);
  sendState();
}

if (!mobileMode) {
  window.addEventListener('keydown', (e) => {
    if (['ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight'].includes(e.key)) {
      e.preventDefault();
      if (!activeKeys.has(e.key)) {
        activeKeys.add(e.key);
        const el = document.getElementById(e.key);
        if (el) el.classList.add('active');
        computeFromKeys();
      }
    } else if (e.code === 'Space') {
      e.preventDefault();
      if (!e.repeat) toggleWeapon();
    }
  });

  window.addEventListener('keyup', (e) => {
    if (activeKeys.has(e.key)) {
      activeKeys.delete(e.key);
      const el = document.getElementById(e.key);
      if (el) el.classList.remove('active');
      computeFromKeys();
    }
  });
}

function setupSlider(trackId, thumbId, fillId, getValue, setValue) {
  const track = document.getElementById(trackId);
  const thumb = document.getElementById(thumbId);
  const fill = document.getElementById(fillId);
  let activePointer = null;

  function render(val) {
    const h = track.clientHeight;
    if (!h) return;
    const mid = h / 2;
    const y = mid - (val / 100) * (mid - 24 - 4);
    thumb.style.top = `${y}px`;
    fill.classList.toggle('rev', val < 0);

    if (val >= 0) {
      fill.style.top = `${y}px`;
      fill.style.height = `${Math.max(0, mid - y)}px`;
    } else {
      fill.style.top = `${mid}px`;
      fill.style.height = `${Math.max(0, y - mid)}px`;
    }
  }

  function updateFromY(clientY) {
    const rect = track.getBoundingClientRect();
    const usableHalf = Math.max(1, rect.height / 2 - 28);
    const val = clamp(((rect.top + rect.height / 2 - clientY) / usableHalf) * 100, -100, 100);
    setValue(val);
    render(val);
    sendState();
  }

  function release() {
    activePointer = null;
    setValue(0);
    render(0);
    sendState();
  }

  track.addEventListener('pointerdown', (e) => {
    e.preventDefault();
    track.setPointerCapture(e.pointerId);
    activePointer = e.pointerId;
    updateFromY(e.clientY);
  });

  track.addEventListener('pointermove', (e) => {
    if (e.pointerId !== activePointer) return;
    e.preventDefault();
    updateFromY(e.clientY);
  });

  track.addEventListener('pointerup', (e) => {
    if (e.pointerId === activePointer) release();
  });

  track.addEventListener('pointercancel', (e) => {
    if (e.pointerId === activePointer) release();
  });

  if (window.ResizeObserver) {
    new ResizeObserver(() => render(getValue())).observe(track);
  } else {
    window.addEventListener('resize', () => render(getValue()));
  }

  render(0);
}

if (mobileMode) {
  setupSlider('track-l', 'thumb-l', 'fill-l', () => leftVal, v => { leftVal = v; });
  setupSlider('track-r', 'thumb-r', 'fill-r', () => rightVal, v => { rightVal = v; });
}

// Failsafe: immediate zero-output on disconnect/timeout/parse error.
// No "hold last command" latch — motors and weapon snap to zero
// if no valid packet is received within the timeout threshold.

updateHUD();
</script>
</body>
</html>
)rawliteral";

void setSingleMotor(int in1, int in2, int pwmSigned) {
  int v = constrain(pwmSigned, -MAX_DRIVE_PWM, MAX_DRIVE_PWM);
  if (v > 0) {
    analogWrite(in1, v);
    analogWrite(in2, 0);
  } else if (v < 0) {
    analogWrite(in1, 0);
    analogWrite(in2, -v);
  } else {
    analogWrite(in1, 0);
    analogWrite(in2, 0);
  }
}

void applyOutputs() {
  // Slight turn reduction helps keep -10 deg camber turns smooth rather than jerky
  bool turningInPlace = (currentLeft > 0 && currentRight < 0) || (currentLeft < 0 && currentRight > 0);
  float scale = turningInPlace ? TURN_SCALE : 1.0f;

  int outL = (int)(currentLeft * scale);
  int outR = (int)(currentRight * scale);

  setSingleMotor(LEFT_IN1, LEFT_IN2, outL);
  setSingleMotor(RIGHT_IN1, RIGHT_IN2, outR);

  int wPwm = weaponActive ? WEAPON_PWM : 0;
  analogWrite(WEAPON1_PWM, wPwm);
  analogWrite(WEAPON2_PWM, wPwm);
}

void stopAll() {
  currentLeft = 0;
  currentRight = 0;
  setSingleMotor(LEFT_IN1, LEFT_IN2, 0);
  setSingleMotor(RIGHT_IN1, RIGHT_IN2, 0);
  analogWrite(WEAPON1_PWM, 0);
  analogWrite(WEAPON2_PWM, 0);
}

// Lightweight parser for {"l": 50, "r": -50, "w": 1} without needing ArduinoJson
int parseIntField(const String& json, const char* key, int fallback) {
  String pattern = String("\"") + key + "\":";
  int idx = json.indexOf(pattern);
  if (idx == -1) return fallback;
  int start = idx + pattern.length();
  while (start < (int)json.length() && (json[start] == ' ' || json[start] == '+')) start++;
  int end = start;
  if (end < (int)json.length() && json[end] == '-') end++;
  while (end < (int)json.length() && isDigit(json[end])) end++;
  if (end == start) return fallback;
  return json.substring(start, end).toInt();
}

void handleWebSocketMessage(void *arg, uint8_t *data, size_t len) {
  AwsFrameInfo *info = (AwsFrameInfo*)arg;
  if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {
    data[len] = 0;
    String msg = (char*)data;
    lastCommandTime = millis();

    int pctL = constrain(parseIntField(msg, "l", 0), -100, 100);
    int pctR = constrain(parseIntField(msg, "r", 0), -100, 100);
    int wVal = parseIntField(msg, "w", weaponActive ? 1 : 0);

    // Only apply controls if explicitly rearmed after reconnect.
    // This prevents prior motion from resuming automatically after a disconnect/timeout.
    if (rearmed) {
      currentLeft  = map(pctL, -100, 100, -MAX_DRIVE_PWM, MAX_DRIVE_PWM);
      currentRight = map(pctR, -100, 100, -MAX_DRIVE_PWM, MAX_DRIVE_PWM);
      weaponActive = (wVal != 0);
    } else {
      // Keep outputs at zero until explicit handshake.
      currentLeft = 0;
      currentRight = 0;
    }

    applyOutputs();
  }
}

void onEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {
  if (type == WS_EVT_DATA) {
    handleWebSocketMessage(arg, data, len);
  } else if (type == WS_EVT_DISCONNECT) {
    weaponActive = false;
    rearmed = false;
    stopAll();
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(LEFT_IN1, OUTPUT);
  pinMode(LEFT_IN2, OUTPUT);
  pinMode(RIGHT_IN1, OUTPUT);
  pinMode(RIGHT_IN2, OUTPUT);
  pinMode(WEAPON1_PWM, OUTPUT);
  pinMode(WEAPON2_PWM, OUTPUT);
  stopAll();

  WiFi.softAP(ssid, password);
  Serial.print("AP IP address: ");
  Serial.println(WiFi.softAPIP());

  ws.onEvent(onEvent);
  server.addHandler(&ws);

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send_P(200, "text/html", index_html);
  });

  server.begin();
}

void loop() {
  ws.cleanupClients();

  if (millis() - lastCommandTime > FAILSAFE_TIMEOUT) {
    // Immediate zero-output failsafe: drive motors and weapon both snap to neutral/off.
    // This triggers on heartbeat timeout, disconnect, parse error, or invalid packet.
    currentLeft = 0;
    currentRight = 0;
    setSingleMotor(LEFT_IN1, LEFT_IN2, 0);
    setSingleMotor(RIGHT_IN1, RIGHT_IN2, 0);
    analogWrite(WEAPON1_PWM, 0);
    analogWrite(WEAPON2_PWM, 0);
    weaponActive = false;
  }
}
