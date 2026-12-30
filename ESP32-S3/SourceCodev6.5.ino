#include <WiFi.h>
#include <esp_eap_client.h>   // WPA2-Enterprise (UTeM-Net), core 3.x
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP32Servo.h>
#include <time.h>
#include <Preferences.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>

// ===================================
//  WiFi
// ===================================
// Turutan: 0 = Rumah > 1 = Hotspot > 2 = UTeM-Net
const char* HOME_SSID    = "BERC-House_2.4G";
const char* HOME_PASS    = "NAKbersyukur";
const char* HOTSPOT_SSID = "LINE";
const char* HOTSPOT_PASS = "linesinggit";
const char* ENT_SSID     = "UTeM-Net";
const char* ENT_USER     = "B122410014";
const char* ENT_PASS     = "1UTeM@PPPK";

// Web login
#define AUTH_ENABLED 1
const char* WEB_USER = "Group5";
const char* WEB_PASS = "qcare12345";

WebServer server(80);

// ThingSpeak (log data sahaja: 1 pH, 2 Kekeruhan, 3 Feeder, 4 Pump Status)
const char* TS_WRITE_KEY = "Y1I61A7QRQ4MGAHJ";
const unsigned long TS_INTERVAL = 15000UL;   // free plan: minimum 15 s
unsigned long lastTsUpload = 0;
unsigned long lastFeedMs = 0;                // masa makan terakhir dimulakan (untuk field 3)
unsigned long lastRemoteFeed = 0;

// MQTT (arahan masa nyata: makan ikan & pam). Topik mesti sama dengan config.js
const char* MQTT_HOST   = "broker.hivemq.com";
const uint16_t MQTT_PORT = 1883;
const char* TOPIC_CMD   = "qcare-47b17f17ddfb/cmd";
const char* TOPIC_STATE = "qcare-47b17f17ddfb/state";
WiFiClient mqttNet;
PubSubClient mqtt(mqttNet);
unsigned long lastMqttTry = 0, lastMqttPub = 0;
int mqttLastSig = -1;

// ===================================
// PORT IO
// ===================================
#define PH_PIN 4
#define TURBIDITY_PIN 7
#define RELAY_PIN 2
#define SERVO_PIN 1
#define I2C_SDA 9
#define I2C_SCL 10
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
bool oledReady = false;

Servo feederServo;

// ===================================
// IKON OLED (BITMAP)
// ===================================
// Ikon WiFi 8x8
const unsigned char icon_wifi[] PROGMEM = {
  0x7E, 0x81, 0x3C, 0x42, 0x18, 0x00, 0x18, 0x00
};

// Ikon pH 16x16
const unsigned char icon_drop[] PROGMEM = {
  0x01, 0x80, 0x03, 0xC0, 0x07, 0xE0, 0x0F, 0xF0,
  0x1F, 0xF8, 0x3F, 0xFC, 0x3F, 0xFC, 0x7F, 0xFE,
  0x7F, 0xFE, 0x7F, 0xFE, 0x7F, 0xFE, 0x3F, 0xFC,
  0x1F, 0xF8, 0x0F, 0xF0, 0x03, 0xC0, 0x00, 0x00
};

// Ikon Kekeruhan 16x16
const unsigned char icon_wave[] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x18, 0x18, 0x3C, 0x3C,
  0x66, 0x66, 0xC3, 0xC3, 0x00, 0x00, 0x18, 0x18,
  0x3C, 0x3C, 0x66, 0x66, 0xC3, 0xC3, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00
};

// ======================
// SISTEM SENSOR & MASA
// ======================
float phValue = 0.0;
float phVoltage = 0.0;   
float phAdc = 0.0;       
int turbidityPercent = 0;
int phMv = 0;     // voltage sensor pH (mV)
int turbMv = 0;   // voltage sensor kekeruhan (mV)
bool isPumpOn = false;
int pumpMode = 0;     // 0 = AUTO, 1 = MANUAL ON, 2 = MANUAL OFF

// ---- Kalibrasi pH (buffer sebenar: 4.00, 6.86, 9.18) ----
const float BUF_PH[3] = {4.00, 6.86, 9.18};
const float DEF_V[3]  = {3.085, 2.561, 2.126};   // voltage yang anda ukur
float calV[3]         = {3.085, 2.561, 2.126};   // voltage kerja (dimuat dari flash)
float phSlope = 0, phIntercept = 0;              // pH = phSlope * V + phIntercept
bool  phCalOK = false;
Preferences pref;

const float NISBAH_DIVIDER = 1.0;                // 0.667 jika guna divider 10k + 20k
const float ADC_SAFE_MAX   = 3.10;               // di atas ini ADC ESP32 tidak tepat

const char* ntpServer = "pool.ntp.org";
const long  gmtOffset_sec = 28800; // Malaysia GMT+8
const int   daylightOffset_sec = 0;

bool fedMorning = false;
bool fedEvening = false;
int lastScheduleDay = -1;

// Pemasa Pintar (Non-Blocking)
unsigned long previousMillis = 0;
const long interval = 1000;

// SERVO FEEDER 
const int SERVO_MIN_ANGLE = 0;
const int SERVO_MAX_ANGLE = 60;
const int SERVO_STEP_DEG  = 3;                
const unsigned long SERVO_STEP_MS = 10;        

enum FeedState { FEED_IDLE, FEED_FORWARD, FEED_RETURN };
FeedState feedState = FEED_IDLE;
int servoAngle = SERVO_MIN_ANGLE;
unsigned long lastStepMs = 0;

// WiFi / mDNS
bool mdnsStarted = false;
unsigned long lastWifiTry = 0;
int wifiIdx = 0;               // rangkaian yang sedang dicuba
bool wifiWasConnected = false;

// ===================================
// HELPERS (non-blocking time)
// ===================================
bool getTimeNow(struct tm &t) {
  time_t now;
  time(&now);
  localtime_r(&now, &t);
  return t.tm_year > 120;          // year > 2020 means NTP has synced
}

void fmtTime(char* buf, size_t n, const struct tm &t, bool withDate) {
  int hour12 = t.tm_hour % 12;
  if (hour12 == 0) hour12 = 12;
  const char* ap = (t.tm_hour >= 12) ? "PM" : "AM";
  if (withDate) {
    snprintf(buf, n, "%02d/%02d/%04d | %02d:%02d %s",
             t.tm_mday, t.tm_mon + 1, t.tm_year + 1900, hour12, t.tm_min, ap);
  } else {
    snprintf(buf, n, "%02d:%02d %s", hour12, t.tm_min, ap);
  }
}

// ===================================
// PUMP & FEEDER
// ===================================
void setPump(bool on) {
  digitalWrite(RELAY_PIN, on ? HIGH : LOW); // Logik relay asal: HIGH = ON
  isPumpOn = on;
}

void stopFeeder() {
  servoAngle = SERVO_MIN_ANGLE;
  feederServo.write(SERVO_MAX_ANGLE - servoAngle);  // terbalik = ikut arah jam   (rehat di 90 darjah)
}

void startFeed() {
  if (feedState != FEED_IDLE) return;   // ignore if already moving
  servoAngle = SERVO_MIN_ANGLE;
  feederServo.write(SERVO_MAX_ANGLE - servoAngle);  // terbalik = ikut arah jam
  lastStepMs = millis();
  lastFeedMs = millis();
  feedState = FEED_FORWARD;             
}

void updateFeeder() {
  if (feedState == FEED_IDLE) return;
  if (millis() - lastStepMs < SERVO_STEP_MS) return;
  lastStepMs = millis();

  if (feedState == FEED_FORWARD) {
    servoAngle += SERVO_STEP_DEG;
    if (servoAngle >= SERVO_MAX_ANGLE) {
      servoAngle = SERVO_MAX_ANGLE;
      feedState = FEED_RETURN;          
    }
  } else { // FEED_RETURN
    servoAngle -= SERVO_STEP_DEG;
    if (servoAngle <= SERVO_MIN_ANGLE) {
      servoAngle = SERVO_MIN_ANGLE;
      feedState = FEED_IDLE;            
    }
  }
  feederServo.write(SERVO_MAX_ANGLE - servoAngle);  // terbalik = ikut arah jam
}

void updatePump() {
  // manual ON
  if (pumpMode == 1) { if (!isPumpOn) setPump(true); return; }
  // manual OFF
  if (pumpMode == 2) { if (isPumpOn)  setPump(false); return; }

  // AUTO
  if (turbidityPercent > 20 && !isPumpOn) {
    setPump(true);
    Serial.println("Air kotor. Pam automatik ON.");
  }
  else if (turbidityPercent <= 0 && isPumpOn) {
    setPump(false);
    Serial.println("Air jernih. Pam automatik OFF.");
  }
}

// ===================================
// pH SENSOR
// ===================================
// Cari garis lurus pH = m*V + b melalui 3 titik kalibrasi (least squares)
bool fitCalibration() {
  float meanV = (calV[0] + calV[1] + calV[2]) / 3.0;
  float meanP = (BUF_PH[0] + BUF_PH[1] + BUF_PH[2]) / 3.0;
  float sxy = 0, sxx = 0;
  for (int i = 0; i < 3; i++) {
    sxy += (calV[i] - meanV) * (BUF_PH[i] - meanP);
    sxx += (calV[i] - meanV) * (calV[i] - meanV);
  }
  phCalOK = false;
  if (sxx < 0.01) return false;                  // voltage terlalu dekat antara satu sama lain
  float m = sxy / sxx;
  if (m > -3.0 || m < -8.0) return false;        // modul biasa ~ -5.4 pH/V (0.185 V per pH)
  phSlope = m;
  phIntercept = meanP - m * meanV;
  phCalOK = true;
  return true;
}

void saveCalibration() {
  pref.begin("phcal2", false);
  pref.putFloat("v0", calV[0]);
  pref.putFloat("v1", calV[1]);
  pref.putFloat("v2", calV[2]);
  pref.end();
}

void loadCalibration() {
  pref.begin("phcal2", true);
  calV[0] = pref.getFloat("v0", DEF_V[0]);
  calV[1] = pref.getFloat("v1", DEF_V[1]);
  calV[2] = pref.getFloat("v2", DEF_V[2]);
  pref.end();
  if (!fitCalibration()) {                       // simpanan rosak -> guna nilai asal
    for (int i = 0; i < 3; i++) calV[i] = DEF_V[i];
    fitCalibration();
  }
}

void printCalibration() {
  Serial.println("---- Kalibrasi pH ----");
  for (int i = 0; i < 3; i++) {
    Serial.printf("Buffer pH %.2f -> %.3f V (fit: pH %.2f)\n",
                  BUF_PH[i], calV[i], phSlope * calV[i] + phIntercept);
  }
  Serial.printf("pH = %.3f * V + %.3f  (%.3f V per pH)\n",
                phSlope, phIntercept, -1.0 / phSlope);
}

float voltageKePH(float v) {
  return constrain(phSlope * v + phIntercept, 0.0, 14.0);
}

// Baca voltage modul pH: 20 sampel, buang 3 terendah + 3 tertinggi, purata
float sampelVoltagePH(float &adcAvg) {
  const int SAMPEL = 20;
  int mv[SAMPEL];
  long adcTotal = 0;
  for (int i = 0; i < SAMPEL; i++) {
    adcTotal += analogRead(PH_PIN);
    mv[i] = analogReadMilliVolts(PH_PIN);        // sudah dikalibrasi oleh ESP32
    delay(2);
  }
  for (int i = 1; i < SAMPEL; i++) {             // insertion sort
    int key = mv[i], j = i - 1;
    while (j >= 0 && mv[j] > key) { mv[j + 1] = mv[j]; j--; }
    mv[j + 1] = key;
  }
  long total = 0;
  for (int i = 3; i < SAMPEL - 3; i++) total += mv[i];
  adcAvg = adcTotal / (float)SAMPEL;
  float vPin = (total / (float)(SAMPEL - 6)) / 1000.0;
  return vPin / NISBAH_DIVIDER;                  // voltage asal dari modul pH
}

void bacaPH() {
  phVoltage = sampelVoltagePH(phAdc);
  phValue = voltageKePH(phVoltage);
}

// Kalibrasi satu buffer: idx 0 = pH 4.00, 1 = pH 6.86, 2 = pH 9.18
void kalibrasiBuffer(int idx) {
  Serial.printf("Kalibrasi pH %.2f... jangan alihkan probe.\n", BUF_PH[idx]);
  delay(2000);
  float sum = 0, dummy;
  for (int i = 0; i < 5; i++) sum += sampelVoltagePH(dummy);
  float v = sum / 5.0;

  float lama = calV[idx];
  calV[idx] = v;
  if (!fitCalibration()) {
    calV[idx] = lama;                            // tolak nilai tidak sah
    fitCalibration();
    Serial.printf("GAGAL (%.3f V tidak sah). Semak buffer / probe. Nilai lama dikekalkan.\n", v);
    return;
  }
  if (v * NISBAH_DIVIDER > ADC_SAFE_MAX)
    Serial.println("AMARAN: voltage melebihi julat selamat ADC, ketepatan berkurang.");
  saveCalibration();
  Serial.printf("pH %.2f disimpan: %.3f V\n", BUF_PH[idx], v);
  printCalibration();
}

// Arahan Serial: 4 / 6 / 9 = kalibrasi buffer, p = papar, r = reset
void checkSerialCal() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if      (cmd == "4") kalibrasiBuffer(0);
  else if (cmd == "6") kalibrasiBuffer(1);
  else if (cmd == "9") kalibrasiBuffer(2);
  else if (cmd == "p") printCalibration();
  else if (cmd == "r") {
    for (int i = 0; i < 3; i++) calV[i] = DEF_V[i];
    fitCalibration();
    saveCalibration();
    Serial.println("Kalibrasi diset semula ke nilai asal.");
    printCalibration();
  } else if (cmd.length() > 0) {
    Serial.println("Arahan: 4 = pH 4.00 | 6 = pH 6.86 | 9 = pH 9.18 | p = papar | r = reset");
  }
}

// ===================================
// INTERFACE APP (HTML, CSS, JS)
// ===================================
const char INDEX_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="ms"><head><meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>QCare Aquaria</title>
<style>
:root{--bg:#f1f5f9;--card:#fff;--box:#f8fafc;--txt:#1e293b;--sub:#64748b;--blue:#0ea5e9;--green:#10b981;--red:#ef4444}
@media(prefers-color-scheme:dark){:root{--bg:#0f172a;--card:#1e293b;--box:#0f172a;--txt:#e2e8f0;--sub:#94a3b8}}
*{box-sizing:border-box}
body{margin:0;padding:16px;background:var(--bg);color:var(--txt);font-family:system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;text-align:center}
h1{color:var(--blue);margin:6px 0}
.badge{display:inline-block;background:#e0f2fe;color:#0369a1;padding:8px 15px;border-radius:20px;font-size:14px;font-weight:600;margin-bottom:16px}
.card{background:var(--card);border-radius:20px;padding:20px;margin:0 auto 16px;max-width:520px;box-shadow:0 4px 6px rgba(0,0,0,.08)}
.card h3{margin:0 0 14px}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:15px}
.box{background:var(--box);padding:15px;border-radius:15px}
.val{font-size:24px;font-weight:600;color:var(--blue);margin-top:5px}
button{width:100%;padding:14px;border:0;border-radius:15px;font-size:16px;font-weight:600;color:#fff;cursor:pointer}
button:disabled{opacity:.5}
.feed{background:var(--green);margin-bottom:16px}
.status{padding:14px;background:var(--box);border-radius:15px;margin-bottom:12px;font-weight:600}
.row{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
.row button{background:var(--box);color:var(--txt);border:2px solid transparent;padding:12px 4px;font-size:15px}
.row button.active{border-color:var(--blue);color:var(--blue)}
.sub{font-size:12px;color:var(--sub);margin-top:8px}
.cam{position:relative;background:#000;border-radius:15px;overflow:hidden;aspect-ratio:4/3}
.cam img{width:100%;height:100%;object-fit:contain;display:block}
.live{position:absolute;top:8px;left:8px;background:rgba(0,0,0,.65);color:#fff;font-size:12px;font-weight:600;padding:4px 10px;border-radius:12px}
.live i{display:inline-block;width:8px;height:8px;border-radius:50%;background:#94a3b8;margin-right:6px}
.live.on i{background:var(--red)}
.off{position:absolute;inset:0;display:none;align-items:center;justify-content:center;color:#94a3b8;font-size:15px;font-weight:600}
.cam.stopped .off{display:flex}
.cambtn{margin-top:12px;background:var(--green)}
.cambtn.stop{background:var(--red)}
#conn{color:var(--red);font-size:13px;min-height:18px}
#toast{position:fixed;left:50%;bottom:24px;transform:translateX(-50%);background:#111;color:#fff;padding:10px 18px;border-radius:20px;opacity:0;transition:opacity .3s;font-size:14px}
</style></head><body>
<h1>QCare Aquaria</h1>
<div class="badge" id="time">Menunggu Masa NTP...</div>
<div id="conn"></div>

<div class="card"><h3>&#128167; Kualiti Air</h3>
<div class="grid">
 <div class="box">Tahap pH<div class="val" id="ph">--</div></div>
 <div class="box">Kekeruhan<div class="val" id="turb">--</div></div>
</div>
</div>

<div class="card"><h3>&#9881; Kawalan Manual</h3>
<button class="feed" id="feedbtn" onclick="feed()">&#128031; Beri Makan Sekarang</button>
<div class="status">Status Pam: <span id="pumpst">--</span></div>
<div class="row">
 <button id="m_auto" onclick="pump('auto')">Auto</button>
 <button id="m_on" onclick="pump('on')">Buka</button>
 <button id="m_off" onclick="pump('off')">Tutup</button>
</div>
<div class="sub">Auto: hidup jika keruh &gt; 20%, mati jika &le; 0%</div>
</div>

<div class="card"><h3>&#128249; Kamera Akuarium</h3>
<div class="cam">
 <img id="camimg" alt="Kamera akuarium">
 <div class="off">Siaran dihentikan</div>
 <div class="live" id="live"><i></i><span id="camst">Menyambung...</span></div>
</div>
<div class="sub">Siaran langsung dari ESP32-CAM</div>
<button class="cambtn" id="cambtn" onclick="camToggle()">&#9654; Mula Siaran</button>
</div>
<div class="sub" id="sys"></div>
<div id="toast"></div>

<script>
const $=id=>document.getElementById(id);
function toast(m){const t=$('toast');t.textContent=m;t.style.opacity=1;setTimeout(()=>t.style.opacity=0,2500);}
async function api(p){try{const r=await fetch(p,{method:'POST'});return await r.json();}catch(e){return{msg:'Tiada sambungan'};}}
async function feed(){const r=await api('/api/feed');toast(r.msg||'OK');refresh();}
async function pump(m){const r=await api('/api/pump?mode='+m);toast(r.msg||'OK');refresh();}
function render(d){
 $('time').textContent=d.time;
 $('ph').textContent=d.ph.toFixed(2);
 $('turb').textContent=d.turb+'%';
 $('pumpst').textContent=d.pump?'AKTIF':'REHAT';
 $('pumpst').style.color=d.pump?'var(--green)':'var(--red)';
 ['auto','on','off'].forEach(m=>$('m_'+m).classList.toggle('active',d.mode===m));
 $('feedbtn').disabled=d.feedbusy;
 $('sys').textContent='IP '+d.ip+'  |  WiFi '+d.rssi+' dBm  |  Hidup '+Math.floor(d.up/60)+' min';
}
async function refresh(){
 try{const r=await fetch('/api/status',{cache:'no-store'});render(await r.json());$('conn').textContent='';}
 catch(e){$('conn').textContent='Tiada sambungan ke peranti...';}
}
refresh();setInterval(refresh,2000);

// ---- Kamera ESP32-CAM (Mula / Henti siaran) ----
const CAM_URL='https://cam-relay-2lln.onrender.com/stream';   // sama dengan config.js
const CAM_AUTOSTART=true;      // false = siaran tidak bermula sendiri bila halaman dibuka
const BLANK='data:image/gif;base64,R0lGODlhAQABAAAAACH5BAEKAAEALAAAAAABAAEAAAICTAEAOw==';
const camImg=$('camimg');
let camWanted=false, camTimer=null;
function camSet(on,txt){$('live').classList.toggle('on',on);$('camst').textContent=txt;}
function camUI(){
 const b=$('cambtn');
 b.innerHTML=camWanted?'&#9632; Henti Siaran':'&#9654; Mula Siaran';
 b.classList.toggle('stop',camWanted);
 document.querySelector('.cam').classList.toggle('stopped',!camWanted);
}
function camStart(){
 clearTimeout(camTimer);
 camWanted=true;camUI();
 camSet(false,'Menyambung...');
 camImg.src=CAM_URL+'?t='+Date.now();
}
function camStop(){
 camWanted=false;clearTimeout(camTimer);
 camImg.src=BLANK;          // tutup sambungan -> ESP32-CAM berhenti & sejuk
 camSet(false,'Dihentikan');camUI();
}
function camToggle(){camWanted?camStop():camStart();}
camImg.onload=()=>{if(camWanted)camSet(true,'LIVE');};
camImg.onerror=()=>{
 if(!camWanted)return;
 camSet(false,'Kamera terputus, cuba semula...');
 camTimer=setTimeout(camStart,3000);
};
// auto-henti bila tab disembunyikan, sambung semula bila kembali
let camResume=false;
document.addEventListener('visibilitychange',()=>{
 if(document.hidden){camResume=camWanted;if(camWanted)camStop();}
 else if(camResume){camResume=false;camStart();}
});
camUI();camSet(false,'Dihentikan');
if(CAM_AUTOSTART)camStart();
</script></body></html>)HTML";

// ===================================
// WEBSERVER
// ===================================
bool authOk() {
#if AUTH_ENABLED
  if (!server.authenticate(WEB_USER, WEB_PASS)) {
    server.requestAuthentication();
    return false;
  }
#endif
  return true;
}

void sendResult(bool ok, const char* msg) {
  char buf[160];
  snprintf(buf, sizeof(buf), "{\"ok\":%s,\"msg\":\"%s\"}", ok ? "true" : "false", msg);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", buf);
}

void handleRoot() {
  if (!authOk()) return;
  server.send_P(200, "text/html", INDEX_HTML);
}

void handleStatus() {
  if (!authOk()) return;
  struct tm t;
  char ts[40];
  if (getTimeNow(t)) fmtTime(ts, sizeof(ts), t, true);
  else strcpy(ts, "Menunggu Masa NTP...");

  const char* modeStr = (pumpMode == 0) ? "auto" : (pumpMode == 1 ? "on" : "off");
  bool wifiOk = (WiFi.status() == WL_CONNECTED);
  String ip = wifiOk ? WiFi.localIP().toString() : String("--");

  char buf[512];
  snprintf(buf, sizeof(buf),
    "{\"time\":\"%s\",\"ph\":%.2f,\"turb\":%d,\"pump\":%s,\"mode\":\"%s\","
    "\"feedbusy\":%s,\"rssi\":%d,\"ip\":\"%s\",\"up\":%lu}",
    ts, phValue, turbidityPercent, isPumpOn ? "true" : "false", modeStr,
    (feedState != FEED_IDLE) ? "true" : "false",
    wifiOk ? WiFi.RSSI() : 0, ip.c_str(), (unsigned long)(millis() / 1000UL));
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", buf);
}

void handleFeed() {
  if (!authOk()) return;
  if (feedState != FEED_IDLE) { sendResult(false, "Sedang memberi makan"); return; }
  Serial.println("Memberi ikan makan manual...");
  startFeed();
  sendResult(true, "Makanan diberi");
}

void handlePump() {
  if (!authOk()) return;
  String m = server.arg("mode");
  if (m == "on")        { pumpMode = 1; setPump(true);  sendResult(true, "Pam dibuka (manual)"); }
  else if (m == "off")  { pumpMode = 2; setPump(false); sendResult(true, "Pam ditutup (manual)"); }
  else if (m == "auto") { pumpMode = 0;                 sendResult(true, "Mod automatik"); }
  else sendResult(false, "Mod tidak sah");
}

void handleNotFound() {
  server.send(404, "text/plain", "Tidak dijumpai");
}

// ===================================
// WIFI MAINTENANCE
// ===================================
void startWiFi(int idx) {
  wifiIdx = idx;
  lastWifiTry = millis();
  WiFi.disconnect();
  esp_wifi_sta_enterprise_disable();   // matikan mod enterprise sebelum tukar rangkaian
  delay(100);

  if (idx == 0) {
    Serial.printf("Cuba sambung ke %s\n", HOME_SSID);
    WiFi.begin(HOME_SSID, HOME_PASS);
  } else if (idx == 1) {
    Serial.printf("Cuba sambung ke %s\n", HOTSPOT_SSID);
    WiFi.begin(HOTSPOT_SSID, HOTSPOT_PASS);
  } else {
    Serial.printf("Cuba sambung ke %s\n", ENT_SSID);
    WiFi.begin(ENT_SSID, WPA2_AUTH_PEAP, ENT_USER, ENT_USER, ENT_PASS);
  }
}

void maintainWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    if (!wifiWasConnected) {
      wifiWasConnected = true;
      Serial.printf("Tersambung ke %s | IP: %s\n",
                    WiFi.SSID().c_str(), WiFi.localIP().toString().c_str());
    }
    if (!mdnsStarted && MDNS.begin("aquaria")) {
      MDNS.addService("http", "tcp", 80);
      mdnsStarted = true;
      Serial.println("mDNS Bermula");
    }
    return;
  }
  if (mdnsStarted) { MDNS.end(); mdnsStarted = false; }

  if (wifiWasConnected) {              // baru terputus -> mula semula dari rumah
    wifiWasConnected = false;
    startWiFi(0);
    return;
  }

  unsigned long had = (wifiIdx == 2) ? 20000UL : 10000UL;
  if (millis() - lastWifiTry >= had) startWiFi((wifiIdx + 1) % 3);
}

// ===================================
// ARAHAN JAUH (MQTT)  FEED | PUMP_ON | PUMP_OFF | PUMP_AUTO
// ===================================
// Feeder dianggap "sibuk" semasa servo bergerak + 3 s selepas mula, supaya dashboard sempat memaparkan status
bool feederBusy() {
  return feedState != FEED_IDLE || (lastFeedMs != 0 && millis() - lastFeedMs < 3000UL);
}

void handleRemoteCommand(String cmd) {
  cmd.trim(); cmd.toUpperCase();
  if (cmd == "FEED") {
    if (feedState == FEED_IDLE && (lastRemoteFeed == 0 || millis() - lastRemoteFeed > 3000UL)) {
      lastRemoteFeed = millis();
      startFeed();                                   // servo bergerak serta-merta
    }
  }
  else if (cmd == "PUMP_ON")   { pumpMode = 1; setPump(true); }
  else if (cmd == "PUMP_OFF")  { pumpMode = 2; setPump(false); }
  else if (cmd == "PUMP_AUTO") { pumpMode = 0; }
}

void mqttCallback(char* topic, byte* payload, unsigned int len) {
  String cmd;
  for (unsigned int i = 0; i < len && i < 32; i++) cmd += (char)payload[i];
  Serial.printf("MQTT arahan: %s\n", cmd.c_str());
  handleRemoteCommand(cmd);
}

void publishState() {
  if (!mqtt.connected()) return;
  char buf[260];
  snprintf(buf, sizeof(buf),
    "{\"online\":1,\"feed\":%d,\"pump\":%d,\"mode\":%d,\"phmv\":%d,\"tmv\":%d,\"ip\":\"%s\",\"rssi\":%d,\"up\":%lu}",
    feederBusy() ? 1 : 0, isPumpOn ? 1 : 0, pumpMode, phMv, turbMv,
    WiFi.localIP().toString().c_str(), (int)WiFi.RSSI(), (unsigned long)(millis() / 1000UL));
  mqtt.publish(TOPIC_STATE, buf, true);              // retained
}
void maintainMqtt() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (!mqtt.connected()) {
    if (lastMqttTry != 0 && millis() - lastMqttTry < 10000UL) return;
    lastMqttTry = millis();
    String id = "qcare-esp-" + String((uint32_t)(ESP.getEfuseMac() & 0xFFFFFF), HEX);
    if (mqtt.connect(id.c_str(), TOPIC_STATE, 0, true, "{\"online\":0}")) {
      mqtt.subscribe(TOPIC_CMD);
      mqttLastSig = -1;                              // paksa hantar status
      Serial.println("MQTT bersambung");
    } else {
      Serial.printf("MQTT gagal, rc=%d\n", mqtt.state());
    }
    return;
  }
  mqtt.loop();
  int sig = (feederBusy() ? 1 : 0) | (isPumpOn ? 2 : 0) | (pumpMode << 2);
  if (sig != mqttLastSig || millis() - lastMqttPub > 10000UL) {
    mqttLastSig = sig;
    lastMqttPub = millis();
    publishState();
  }
}

// ===================================
// THINGSPEAK (log sahaja)
// Field: 1 pH | 2 Kekeruhan % | 3 Feeder (1 = baru diberi makan <60 s)
//        4 Pump Status: 0 AUTO-rehat | 1 AUTO-aktif | 2 MANUAL ON | 3 MANUAL OFF
// ===================================
void uploadThingSpeak() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (feedState != FEED_IDLE) return;                // jangan ganggu servo
  if (millis() - lastTsUpload < TS_INTERVAL) return;
  lastTsUpload = millis();

  int feederRecent = (lastFeedMs != 0 && millis() - lastFeedMs < 60000UL) ? 1 : 0;
  int pumpStatus = (pumpMode == 0) ? (isPumpOn ? 1 : 0) : (pumpMode == 1 ? 2 : 3);

  char url[256];
  snprintf(url, sizeof(url),
    "https://api.thingspeak.com/update?api_key=%s&field1=%.2f&field2=%d&field3=%d&field4=%d",
    TS_WRITE_KEY, phValue, turbidityPercent, feederRecent, pumpStatus);

  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(4);
  HTTPClient http;
  http.setConnectTimeout(4000);
  http.setTimeout(4000);
  if (http.begin(client, url)) {
    int code = http.GET();
    Serial.printf("ThingSpeak HTTP %d\n", code);
    http.end();
  }
}

// ===================================
// MAIN SETUP
// ===================================
void setup() {
  Serial.begin(115200);
  delay(100);

  Serial.println();
  Serial.println("Memulakan QCare Aquaria...");

  // RELAY: HIGH = pam ON, LOW = pam OFF.
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);

  // ADC ESP32-S3.
  analogReadResolution(12);
  analogSetPinAttenuation(PH_PIN, ADC_11db);
  analogSetPinAttenuation(TURBIDITY_PIN, ADC_11db);

  // Muat kalibrasi pH dari flash (atau guna nilai asal anda)
  loadCalibration();

  feederServo.setPeriodHertz(50);
  feederServo.attach(SERVO_PIN, 500, 2400);   // wider pulse range = full 180 degrees
  stopFeeder();                               // rehat di 90 darjah semasa boot
  delay(300);

  // OLED: jika gagal dikesan, sistem terus berjalan tanpa OLED.
  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(100000);

  if (display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    oledReady = true;
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(WHITE);
    display.setCursor(10, 20);
    display.println("QCare Aquaria");
    display.setCursor(10, 36);
    display.println("Memulakan sistem...");
    display.display();
  } else {
    oledReady = false;
  }

  // WiFi dimulakan secara non-blocking.
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false);       // maintainWiFi() yang urus sambungan
  startWiFi(0);

  // Masa Malaysia: UTC+8. NTP sync berlaku di latar belakang.
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

  // WEBSERVER ROUTES.
  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/feed", HTTP_POST, handleFeed);
  server.on("/api/pump", HTTP_POST, handlePump);
  server.onNotFound(handleNotFound);
  server.begin();

  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(mqttCallback);
  mqtt.setKeepAlive(30);
  mqtt.setSocketTimeout(2);                     // elak loop tersekat lama jika broker disekat
  mqtt.setBufferSize(256);
}

// ===================================
// MAIN LOOP
// ===================================
void loop() {
  // Kendalikan permintaan web.
  server.handleClient();

  // Cuba sambung semula WiFi secara berkala jika terputus.
  maintainWiFi();

  // Kawalan feeder tanpa delay panjang.
  updateFeeder();

  // Arahan kalibrasi pH melalui Serial Monitor.
  checkSerialCal();
  maintainMqtt();
  uploadThingSpeak();
  unsigned long currentMillis = millis();

  // Kemas kini sensor, pam, jadual dan OLED setiap 1 saat.
  if (currentMillis - previousMillis >= (unsigned long)interval) {
    previousMillis = currentMillis;

    // BACAAN TURBIDITY: purata beberapa sampel untuk kurangkan noise.
    long turbidityTotal = 0, turbMvTotal = 0;
    for (int i = 0; i < 10; i++) {
      turbidityTotal += analogRead(TURBIDITY_PIN);
      turbMvTotal += analogReadMilliVolts(TURBIDITY_PIN);
      delay(2);
    }
    int turbRaw = (int)(turbidityTotal / 10);
    turbMv = (int)(turbMvTotal / 10);
    turbidityPercent = constrain(map(turbRaw, 133, 1285, 100, 0), 0, 100);

    // BACAAN pH (kalibrasi 3 titik)
    bacaPH();
    phMv = (int)(phVoltage * 1000.0f + 0.5f);


    // PAM AIR (AUTO / MANUAL).
    updatePump();

    // AUTO MAKAN IKAN: 8 pagi dan 6 petang.
    struct tm timeinfo;
    bool timeOk = getTimeNow(timeinfo);

    if (timeOk) {
      // Reset flag sekali sahaja apabila hari bertukar.
      if (lastScheduleDay != timeinfo.tm_yday) {
        lastScheduleDay = timeinfo.tm_yday;
        fedMorning = false;
        fedEvening = false;
      }

      if (timeinfo.tm_hour == 8 &&
          timeinfo.tm_min == 0 &&
          !fedMorning &&
          feedState == FEED_IDLE) {
        Serial.println("Makan pagi automatik!");
        startFeed();
        fedMorning = true;
      }

      if (timeinfo.tm_hour == 18 &&
          timeinfo.tm_min == 0 &&
          !fedEvening &&
          feedState == FEED_IDLE) {
        Serial.println("Makan petang automatik!");
        startFeed();
        fedEvening = true;
      }
    }

    // OLED: hanya kemas kini jika OLED berjaya dimulakan.
    if (oledReady) {
      display.clearDisplay();
      display.setTextSize(1);
      display.setTextColor(WHITE);

      // Masa.
      display.setCursor(0, 0);
      if (timeOk) {
        char tb[24];
        fmtTime(tb, sizeof(tb), timeinfo, false);
        display.print(tb);
      } else {
        display.print("Masa: --:--");
      }

      // Ikon WiFi dan garisan pemisah.
      display.drawBitmap(120, 0, icon_wifi, 8, 8, WHITE);
      display.drawLine(0, 10, 128, 10, WHITE);

      // Status pautan.
      display.setCursor(0, 14);
      if (WiFi.status() == WL_CONNECTED) {
        display.print("Link: aquaria.local");
      } else {
        display.print("WiFi: Menyambung...");
      }

      // pH.
      display.drawBitmap(0, 26, icon_drop, 16, 16, WHITE);
      display.setCursor(20, 26);
      display.print("pH");
      display.setCursor(20, 35);
      display.print(phValue, 2);

      // Kekeruhan.
      display.drawBitmap(64, 26, icon_wave, 16, 16, WHITE);
      display.setCursor(84, 26);
      display.print("Keruh");
      display.setCursor(84, 35);
      display.print(turbidityPercent);
      display.print("%");

      // Status pam.
      if (isPumpOn) {
        display.fillRoundRect(0, 46, 128, 18, 4, WHITE);
        display.setTextColor(BLACK);
        display.setCursor(25, 51);
        display.print("PAM AIR: AKTIF");
      } else {
        display.drawRoundRect(0, 46, 128, 18, 4, WHITE);
        display.setTextColor(WHITE);
        display.setCursor(25, 51);
        display.print("PAM AIR: REHAT");
      }

      display.display();
    }
  }
}
