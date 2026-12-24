#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <ESP32Servo.h>

// =====================================================
// GLASSBOT PRO v2.0 - Glass Cleaning Robot Controller
// =====================================================

const char* ssid = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";

#define IN1 23
#define IN2 22
#define IN3 21
#define IN4 19
#define ESC_PIN 18

Servo esc;
int escSpeed = 1000;
bool calibrationRequested = false;

AsyncWebServer server(80);

void stopMotors() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
  Serial.println("ROBOT: STOP");
}
void moveBackward() {
  Serial.println("ROBOT: FORWARD");
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
}
void moveForward() {
  Serial.println("ROBOT: BACKWARD");
  digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH);
}
void turnRight() {
  Serial.println("ROBOT: LEFT");
  digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
}
void turnLeft() {
  Serial.println("ROBOT: RIGHT");
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH);
}
void calibrateESC() {
  Serial.println("ESC CALIBRATION START...");
  esc.writeMicroseconds(2200); delay(3000);
  esc.writeMicroseconds(1000); delay(3000);
  Serial.println("ESC CALIBRATION COMPLETE!");
}

const char index_html[] PROGMEM = R"RAWHTML(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no">
<title>GLASSBOT PRO</title>
<link href="https://fonts.googleapis.com/css2?family=Orbitron:wght@400;700;900&family=Share+Tech+Mono&display=swap" rel="stylesheet">
<style>
:root {
  --cyan:    #00fff7;
  --blue:    #0066ff;
  --magenta: #ff00aa;
  --yellow:  #ffe600;
  --dark:    #020812;
  --panel:   rgba(0,20,40,0.85);
  --border:  rgba(0,255,247,0.18);
  --glow-c:  0 0 8px #00fff7, 0 0 24px rgba(0,255,247,0.4);
  --glow-m:  0 0 8px #ff00aa, 0 0 24px rgba(255,0,170,0.4);
  --glow-b:  0 0 8px #0066ff, 0 0 24px rgba(0,102,255,0.4);
}
*, *::before, *::after { margin:0; padding:0; box-sizing:border-box; }

html, body {
  width:100%; min-height:100vh;
  background: var(--dark);
  color: #e0f8ff;
  font-family: 'Share Tech Mono', monospace;
  overflow-x: hidden;
}

/* ── SCANLINE OVERLAY ── */
body::before {
  content:'';
  position:fixed; inset:0; pointer-events:none; z-index:9998;
  background: repeating-linear-gradient(
    0deg,
    rgba(0,0,0,0.07) 0px,
    rgba(0,0,0,0.07) 1px,
    transparent 1px,
    transparent 3px
  );
}

/* ── ANIMATED BG GRID ── */
body::after {
  content:'';
  position:fixed; inset:0; pointer-events:none; z-index:0;
  background-image:
    linear-gradient(rgba(0,255,247,0.04) 1px, transparent 1px),
    linear-gradient(90deg, rgba(0,255,247,0.04) 1px, transparent 1px);
  background-size: 40px 40px;
  animation: gridDrift 20s linear infinite;
}
@keyframes gridDrift {
  from { background-position: 0 0; }
  to   { background-position: 40px 40px; }
}

/* ── BOOT SCREEN ── */
#boot {
  position:fixed; inset:0; z-index:9997;
  background: var(--dark);
  display:flex; flex-direction:column; align-items:center; justify-content:center;
  animation: bootFade 0.6s ease 3.2s forwards;
}
@keyframes bootFade { to { opacity:0; visibility:hidden; pointer-events:none; } }

.boot-logo {
  font-family: 'Orbitron', sans-serif;
  font-weight:900;
  font-size: clamp(32px, 8vw, 64px);
  letter-spacing: 0.15em;
  color: var(--cyan);
  text-shadow: var(--glow-c);
  animation: flickerIn 0.8s steps(1) forwards;
}
@keyframes flickerIn {
  0%,20%,40%,60%  { opacity:0; }
  10%,30%,50%,100% { opacity:1; }
}
.boot-sub {
  font-size:12px; letter-spacing:0.3em; color:rgba(0,255,247,0.5);
  margin-top:8px; text-transform:uppercase;
}
.boot-bar-wrap {
  margin-top:40px; width:260px;
  height:3px; background:rgba(0,255,247,0.1);
  border-radius:2px; overflow:hidden;
}
.boot-bar {
  height:100%; width:0%; background:var(--cyan);
  box-shadow: var(--glow-c);
  animation: loadBar 2.8s cubic-bezier(.4,0,.2,1) forwards;
}
@keyframes loadBar { to { width:100%; } }
.boot-lines {
  margin-top:24px; font-size:10px; color:rgba(0,255,247,0.35);
  letter-spacing:0.1em; text-align:center; line-height:1.8;
}
.boot-lines span { display:block; opacity:0; animation: lineIn 0.3s ease forwards; }
.boot-lines span:nth-child(1) { animation-delay:0.3s; }
.boot-lines span:nth-child(2) { animation-delay:0.8s; }
.boot-lines span:nth-child(3) { animation-delay:1.3s; }
.boot-lines span:nth-child(4) { animation-delay:1.8s; }
.boot-lines span:nth-child(5) { animation-delay:2.3s; }
@keyframes lineIn { to { opacity:1; } }

/* ── MAIN APP ── */
#app {
  position:relative; z-index:1;
  opacity:0; animation: appIn 0.5s ease 3.6s forwards;
  max-width:520px; margin:0 auto; padding:16px;
}
@keyframes appIn { to { opacity:1; } }

/* ── HEADER ── */
.hdr {
  text-align:center; padding:28px 16px 20px;
  border:1px solid var(--border);
  background:var(--panel);
  backdrop-filter:blur(12px);
  border-radius:4px;
  margin-bottom:14px;
  position:relative; overflow:hidden;
}
.hdr::before {
  content:'';
  position:absolute; top:0; left:0; right:0; height:2px;
  background: linear-gradient(90deg, transparent, var(--cyan), transparent);
  animation: scanLine 3s ease-in-out infinite;
}
@keyframes scanLine {
  0%   { transform: translateX(-100%); }
  100% { transform: translateX(100%); }
}
.hdr-title {
  font-family:'Orbitron',sans-serif; font-weight:900;
  font-size:clamp(20px,5vw,28px); letter-spacing:0.2em;
  color:var(--cyan); text-shadow:var(--glow-c);
}
.hdr-sub { font-size:10px; letter-spacing:0.25em; color:rgba(0,255,247,0.45); margin-top:4px; }
.corner { position:absolute; width:12px; height:12px; }
.corner.tl { top:6px; left:6px; border-top:1px solid var(--cyan); border-left:1px solid var(--cyan); }
.corner.tr { top:6px; right:6px; border-top:1px solid var(--cyan); border-right:1px solid var(--cyan); }
.corner.bl { bottom:6px; left:6px; border-bottom:1px solid var(--cyan); border-left:1px solid var(--cyan); }
.corner.br { bottom:6px; right:6px; border-bottom:1px solid var(--cyan); border-right:1px solid var(--cyan); }

/* ── STATUS ROW ── */
.status-row {
  display:grid; grid-template-columns:1fr 1fr 1fr;
  gap:8px; margin-bottom:14px;
}
.stat {
  border:1px solid var(--border); background:var(--panel);
  border-radius:4px; padding:12px 8px; text-align:center;
  backdrop-filter:blur(8px); position:relative; overflow:hidden;
}
.stat::after {
  content:''; position:absolute; bottom:0; left:0; right:0; height:1px;
  background: var(--cyan); opacity:0.3;
}
.stat-label { font-size:9px; letter-spacing:0.2em; color:rgba(0,255,247,0.4); margin-bottom:6px; }
.stat-val {
  font-family:'Orbitron',sans-serif; font-weight:700;
  font-size:clamp(11px,3vw,15px); color:var(--cyan);
  text-shadow:var(--glow-c); letter-spacing:0.05em;
}
.stat-val.mag { color:var(--magenta); text-shadow:var(--glow-m); }

/* ── PANEL ── */
.panel {
  border:1px solid var(--border); background:var(--panel);
  backdrop-filter:blur(12px); border-radius:4px;
  padding:20px; margin-bottom:14px; position:relative;
}
.panel-title {
  font-family:'Orbitron',sans-serif; font-size:10px;
  font-weight:700; letter-spacing:0.3em; color:rgba(0,255,247,0.5);
  margin-bottom:18px; text-transform:uppercase;
  display:flex; align-items:center; gap:8px;
}
.panel-title::before {
  content:''; display:block; width:16px; height:1px;
  background:var(--cyan); box-shadow:var(--glow-c);
}
.panel-title::after {
  content:''; flex:1; height:1px;
  background:linear-gradient(90deg,rgba(0,255,247,0.2),transparent);
}

/* ── D-PAD ── */
.dpad {
  display:grid;
  grid-template-columns:1fr 1fr 1fr;
  grid-template-rows:1fr 1fr 1fr;
  gap:8px; width:100%; max-width:240px; margin:0 auto;
  aspect-ratio:1;
}
.dpad-btn {
  border:1px solid rgba(0,255,247,0.2);
  background:rgba(0,255,247,0.04);
  color:var(--cyan); font-family:'Orbitron',sans-serif;
  font-size:18px; font-weight:700;
  border-radius:3px; cursor:pointer;
  display:flex; align-items:center; justify-content:center;
  transition:background 0.1s, box-shadow 0.1s, border-color 0.1s;
  -webkit-user-select:none; user-select:none;
  touch-action:none;
}
.dpad-btn:hover {
  background:rgba(0,255,247,0.1);
  border-color:var(--cyan);
  box-shadow:var(--glow-c);
}
.dpad-btn.active, .dpad-btn:active {
  background:rgba(0,255,247,0.2);
  border-color:var(--cyan);
  box-shadow:var(--glow-c), inset 0 0 12px rgba(0,255,247,0.15);
}
.dpad-stop {
  border-color:rgba(255,0,170,0.3);
  background:rgba(255,0,170,0.04);
  color:var(--magenta);
}
.dpad-stop:hover {
  background:rgba(255,0,170,0.12);
  border-color:var(--magenta);
  box-shadow:var(--glow-m);
}
.dpad-stop.active, .dpad-stop:active {
  background:rgba(255,0,170,0.22);
  box-shadow:var(--glow-m), inset 0 0 12px rgba(255,0,170,0.15);
}
.dpad-empty { background:transparent; border:none; pointer-events:none; }

/* ── SLIDER ── */
.slider-wrap { margin-bottom:8px; }
.slider-top {
  display:flex; justify-content:space-between; align-items:center;
  margin-bottom:10px;
}
.slider-name { font-size:10px; letter-spacing:0.15em; color:rgba(0,255,247,0.45); }
.slider-readout {
  font-family:'Orbitron',sans-serif; font-size:13px; font-weight:700;
  color:var(--yellow); text-shadow:0 0 8px var(--yellow), 0 0 20px rgba(255,230,0,0.4);
  letter-spacing:0.05em;
}
.slider-track {
  position:relative; height:6px;
  background:rgba(0,255,247,0.08);
  border:1px solid rgba(0,255,247,0.15);
  border-radius:2px; overflow:visible;
}
.slider-fill {
  position:absolute; left:0; top:0; bottom:0;
  background:linear-gradient(90deg,#0066ff,#00fff7);
  border-radius:2px;
  box-shadow:0 0 8px rgba(0,255,247,0.6);
  transition:width 0.05s linear;
  pointer-events:none;
}
input[type=range] {
  position:absolute; inset:-6px 0;
  width:100%; height:18px;
  opacity:0; cursor:pointer;
  -webkit-appearance:none;
}

/* ── THROTTLE GAUGE ── */
.gauge-row {
  display:flex; gap:4px; margin-top:14px; height:6px;
}
.gauge-seg {
  flex:1; border-radius:1px;
  background:rgba(0,255,247,0.08);
  border:1px solid rgba(0,255,247,0.1);
  transition:background 0.15s, box-shadow 0.15s;
}
.gauge-seg.on-slow  { background:#0066ff; box-shadow:0 0 6px #0066ff; border-color:#0066ff; }
.gauge-seg.on-med   { background:#00ccff; box-shadow:0 0 6px #00ccff; border-color:#00ccff; }
.gauge-seg.on-fast  { background:#00fff7; box-shadow:0 0 6px #00fff7; border-color:#00fff7; }
.gauge-seg.on-max   { background:#ffe600; box-shadow:0 0 8px #ffe600; border-color:#ffe600; }

/* ── CALIBRATE BUTTON ── */
.cal-btn {
  width:100%; margin-top:16px; padding:14px;
  background:transparent;
  border:1px solid rgba(255,0,170,0.35);
  color:var(--magenta);
  font-family:'Orbitron',sans-serif; font-size:11px; font-weight:700;
  letter-spacing:0.25em; text-transform:uppercase;
  border-radius:3px; cursor:pointer;
  position:relative; overflow:hidden;
  transition:border-color 0.2s, box-shadow 0.2s;
}
.cal-btn::before {
  content:''; position:absolute; inset:0;
  background:linear-gradient(90deg,transparent,rgba(255,0,170,0.08),transparent);
  transform:translateX(-100%);
  transition:transform 0.4s;
}
.cal-btn:hover::before { transform:translateX(100%); }
.cal-btn:hover {
  border-color:var(--magenta);
  box-shadow:var(--glow-m);
}
.cal-btn:disabled {
  opacity:0.35; cursor:not-allowed;
  border-color:rgba(255,255,255,0.1); color:rgba(255,255,255,0.2);
  box-shadow:none;
}

/* ── WARNING ── */
.warn {
  margin-top:12px; padding:10px 12px;
  border-left:2px solid var(--yellow);
  background:rgba(255,230,0,0.05);
  font-size:10px; letter-spacing:0.05em;
  color:rgba(255,230,0,0.6); line-height:1.6;
}
.warn strong { color:var(--yellow); }

/* ── FOOTER ── */
.footer {
  text-align:center; padding:16px;
  font-size:9px; letter-spacing:0.3em;
  color:rgba(0,255,247,0.2);
}

/* ── FLICKER UTILITY ── */
@keyframes pulse-glow {
  0%,100% { opacity:1; }
  50%      { opacity:0.6; }
}
.pulse { animation: pulse-glow 2s ease-in-out infinite; }
</style>
</head>
<body>

<!-- ════════════ BOOT SCREEN ════════════ -->
<div id="boot">
  <div class="boot-logo">GLASSBOT PRO</div>
  <div class="boot-sub">SURFACE CLEANING SYSTEM v2.0</div>
  <div class="boot-bar-wrap"><div class="boot-bar"></div></div>
  <div class="boot-lines">
    <span>► INITIALIZING ESP32 CORE...</span>
    <span>► MOTOR DRIVER ONLINE</span>
    <span>► ESC ARMED AT 1000μs</span>
    <span>► WIFI CONNECTING...</span>
    <span>► SYSTEM READY</span>
  </div>
</div>

<!-- ════════════ MAIN APP ════════════ -->
<div id="app">

  <!-- Header -->
  <div class="hdr">
    <div class="corner tl"></div>
    <div class="corner tr"></div>
    <div class="corner bl"></div>
    <div class="corner br"></div>
    <div class="hdr-title">◈ GLASSBOT PRO</div>
    <div class="hdr-sub">AUTONOMOUS GLASS CLEANING UNIT // ESP32</div>
  </div>

  <!-- Status Row -->
  <div class="status-row">
    <div class="stat">
      <div class="stat-label">SYS STATUS</div>
      <div class="stat-val" id="sysStatus">READY</div>
    </div>
    <div class="stat">
      <div class="stat-label">DRIVE</div>
      <div class="stat-val mag" id="driveStatus">IDLE</div>
    </div>
    <div class="stat">
      <div class="stat-label">BLDC</div>
      <div class="stat-val" id="bldcStatus">STOP</div>
    </div>
  </div>

  <!-- Vehicle Control -->
  <div class="panel">
    <div class="panel-title">Drive Control</div>
    <div class="dpad">
      <div class="dpad-empty"></div>
      <button class="dpad-btn" id="btnF"
        onmousedown="hold('forward')"  onmouseup="release()"
        ontouchstart="hold('forward')" ontouchend="release()">▲</button>
      <div class="dpad-empty"></div>

      <button class="dpad-btn" id="btnL"
        onmousedown="hold('left')"  onmouseup="release()"
        ontouchstart="hold('left')" ontouchend="release()">◀</button>
      <button class="dpad-btn dpad-stop" id="btnS"
        onmousedown="release()" ontouchstart="release()">■</button>
      <button class="dpad-btn" id="btnR"
        onmousedown="hold('right')"  onmouseup="release()"
        ontouchstart="hold('right')" ontouchend="release()">▶</button>

      <div class="dpad-empty"></div>
      <button class="dpad-btn" id="btnB"
        onmousedown="hold('backward')"  onmouseup="release()"
        ontouchstart="hold('backward')" ontouchend="release()">▽</button>
      <div class="dpad-empty"></div>
    </div>
  </div>

  <!-- BLDC Control -->
  <div class="panel">
    <div class="panel-title">BLDC Throttle</div>

    <div class="slider-wrap">
      <div class="slider-top">
        <span class="slider-name">PULSE WIDTH</span>
        <span class="slider-readout"><span id="escVal">1000</span> μs</span>
      </div>
      <div class="slider-track">
        <div class="slider-fill" id="sliderFill" style="width:0%"></div>
        <input type="range" min="1000" max="2200" value="1000"
               oninput="setESC(this.value)" id="escSlider">
      </div>
    </div>

    <!-- Gauge segments -->
    <div class="gauge-row" id="gauge">
      <div class="gauge-seg" id="g1"></div>
      <div class="gauge-seg" id="g2"></div>
      <div class="gauge-seg" id="g3"></div>
      <div class="gauge-seg" id="g4"></div>
      <div class="gauge-seg" id="g5"></div>
      <div class="gauge-seg" id="g6"></div>
      <div class="gauge-seg" id="g7"></div>
      <div class="gauge-seg" id="g8"></div>
      <div class="gauge-seg" id="g9"></div>
      <div class="gauge-seg" id="g10"></div>
      <div class="gauge-seg" id="g11"></div>
      <div class="gauge-seg" id="g12"></div>
    </div>

    <button class="cal-btn" id="calBtn" onclick="calibrate()">
      ⟳ &nbsp;CALIBRATE ESC
    </button>

    <div class="warn">
      <strong>⚠ CAUTION:</strong> Remove all propellers before ESC calibration.
      Power-cycle ESC within 3 sec of pressing calibrate. Total time ~6s.
    </div>
  </div>

  <div class="footer">GLASSBOT PRO v2.0 &nbsp;//&nbsp; ESP32 &nbsp;//&nbsp; ASYNC WEB CTRL</div>
</div>

<script>
var activeCmd = null;
var activeBtn = null;

function setStatus(id, val) {
  document.getElementById(id).textContent = val;
}

function hold(cmd) {
  if (activeCmd === cmd) return;
  activeCmd = cmd;
  var map = { forward:'btnF', backward:'btnB', left:'btnL', right:'btnR' };
  if (activeBtn) document.getElementById(activeBtn).classList.remove('active');
  activeBtn = map[cmd];
  if (activeBtn) document.getElementById(activeBtn).classList.add('active');
  setStatus('sysStatus', 'RUN');
  setStatus('driveStatus', cmd.toUpperCase());
  fetch('/' + cmd);
}

function release() {
  if (!activeCmd) return;
  activeCmd = null;
  if (activeBtn) document.getElementById(activeBtn).classList.remove('active');
  activeBtn = null;
  document.getElementById('btnS').classList.add('active');
  setTimeout(function(){ document.getElementById('btnS').classList.remove('active'); }, 200);
  setStatus('sysStatus', 'READY');
  setStatus('driveStatus', 'IDLE');
  fetch('/stop');
}

function setESC(val) {
  val = parseInt(val);
  document.getElementById('escVal').textContent = val;

  // Fill bar
  var pct = ((val - 1000) / 1200) * 100;
  document.getElementById('sliderFill').style.width = pct + '%';

  // Gauge
  var segs = 12;
  var filled = Math.round((pct / 100) * segs);
  for (var i = 1; i <= segs; i++) {
    var el = document.getElementById('g' + i);
    el.className = 'gauge-seg';
    if (i <= filled) {
      if (i <= 3)       el.classList.add('on-slow');
      else if (i <= 6)  el.classList.add('on-med');
      else if (i <= 9)  el.classList.add('on-fast');
      else              el.classList.add('on-max');
    }
  }

  // BLDC label
  var label = 'STOP';
  if (val > 1050)  label = 'SLOW';
  if (val > 1400)  label = 'MED';
  if (val > 1800)  label = 'FAST';
  if (val > 2050)  label = 'MAX';
  setStatus('bldcStatus', label);

  fetch('/esc?speed=' + val);
}

function calibrate() {
  if (!confirm('⚠ Remove propellers!\n\nPower-cycle the ESC within 3 sec of pressing OK.\n\nProceed with calibration?')) return;
  var btn = document.getElementById('calBtn');
  btn.disabled = true;
  btn.textContent = '⟳  CALIBRATING...';
  setStatus('sysStatus', 'CALIBRATING');
  fetch('/calibrate').then(function() {
    setTimeout(function() {
      btn.disabled = false;
      btn.innerHTML = '⟳ &nbsp;CALIBRATE ESC';
      setStatus('sysStatus', 'READY');
      alert('✓ ESC calibration complete.');
    }, 7000);
  });
}

// Prevent accidental page close mid-operation
window.addEventListener('beforeunload', function(e){ e.preventDefault(); e.returnValue=''; });

// Cancel touch drift
document.addEventListener('touchmove', function(e){ e.preventDefault(); }, { passive:false });
</script>
</body>
</html>
)RAWHTML";

void setup() {
  Serial.begin(115200);
  Serial.println("\n================================");
  Serial.println("  GLASSBOT PRO v2.0 STARTING");
  Serial.println("================================");

  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  stopMotors();

  esc.setPeriodHertz(50);
  esc.attach(ESC_PIN, 1000, 2200);
  esc.writeMicroseconds(1000);
  delay(2000);
  Serial.println("ESC initialized and armed");

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500); Serial.print("."); attempts++;
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi Connected!");
    Serial.print("IP: "); Serial.println(WiFi.localIP());
  } else {
    Serial.println("\nWiFi FAILED!");
  }

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ r->send_P(200,"text/html",index_html); });
  server.on("/forward",  HTTP_GET, [](AsyncWebServerRequest *r){ moveForward();  r->send(200,"text/plain","OK"); });
  server.on("/backward", HTTP_GET, [](AsyncWebServerRequest *r){ moveBackward(); r->send(200,"text/plain","OK"); });
  server.on("/left",     HTTP_GET, [](AsyncWebServerRequest *r){ turnLeft();     r->send(200,"text/plain","OK"); });
  server.on("/right",    HTTP_GET, [](AsyncWebServerRequest *r){ turnRight();    r->send(200,"text/plain","OK"); });
  server.on("/stop",     HTTP_GET, [](AsyncWebServerRequest *r){ stopMotors();   r->send(200,"text/plain","OK"); });
  server.on("/esc", HTTP_GET, [](AsyncWebServerRequest *r){
    if (r->hasParam("speed")) {
      escSpeed = r->getParam("speed")->value().toInt();
      esc.writeMicroseconds(escSpeed);
      Serial.printf("ESC: %d us\n", escSpeed);
    }
    r->send(200,"text/plain","OK");
  });
  server.on("/calibrate", HTTP_GET, [](AsyncWebServerRequest *r){
    calibrationRequested = true;
    r->send(200,"text/plain","Calibrating...");
  });

  server.begin();
  Serial.println("================================");
  Serial.println("GLASSBOT PRO READY!");
  Serial.print("Open: http://"); Serial.println(WiFi.localIP());
  Serial.println("================================");
}

void loop() {
  if (calibrationRequested) {
    calibrationRequested = false;
    calibrateESC();
  }
}
