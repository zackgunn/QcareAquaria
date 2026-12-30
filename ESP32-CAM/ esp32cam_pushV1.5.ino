// ESP32-CAM (AI-Thinker) -> pushes JPEG frames to a public HTTPS relay server.
// Works from any network: the camera only makes OUTGOING connections.
#include "esp_camera.h"
#include <WiFi.h>
#include <esp_eap_client.h>   // WPA2-Enterprise (UTeM-Net), core 3.x
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <PubSubClient.h>

// ---------- EDIT THESE ----------
// Turutan: Rumah > Hotspot > UTeM-Net
const char* HOME_SSID    = "BERC-House_2.4G";
const char* HOME_PASS    = "NAKbersyukur";
const char* HOTSPOT_SSID = "LINE";
const char* HOTSPOT_PASS = "linesinggit";
const char* ENT_SSID     = "UTeM-Net";
const char* ENT_USER     = "B122410014";
const char* ENT_PASS     = "1UTeM@PPPK";
const char* UPLOAD_URL = "https://cam-relay-2lln.onrender.com/upload"; // your relay server
const char* API_KEY    = "77271dfd1a3e54cf46c4cdd9486d65f7";           // must match server
const int   FRAME_DELAY_MS = 0;                                  // 0 = as fast as possible
const framesize_t FRAME_SIZE = FRAMESIZE_QVGA;                   // QVGA 320x240 (fast). Try FRAMESIZE_CIF 400x296 or VGA if network is good
const int   JPEG_QUALITY = 12;                                   // higher number = smaller file = faster (10..20 good)
const bool  FLIP_180 = true;                                     // rotate image 180 degrees

// MQTT untuk lampu flash (mesti sama dengan broker & topik ESP32-S3 / config.js)
const char* MQTT_HOST      = "broker.hivemq.com";
const uint16_t MQTT_PORT   = 1883;
const char* TOPIC_CAM      = "qcare-47b17f17ddfb/cam";       // terima: FLASH_ON / FLASH_OFF
const char* TOPIC_CAMSTATE = "qcare-47b17f17ddfb/camstate";  // hantar: ON / OFF (retained)
// --------------------------------

#define FLASH_PIN 4      // LED flash terbina dalam AI-Thinker

// AI-Thinker pin map
#define PWDN_GPIO_NUM 32
#define RESET_GPIO_NUM -1
#define XCLK_GPIO_NUM 0
#define SIOD_GPIO_NUM 26
#define SIOC_GPIO_NUM 27
#define Y9_GPIO_NUM 35
#define Y8_GPIO_NUM 34
#define Y7_GPIO_NUM 39
#define Y6_GPIO_NUM 36
#define Y5_GPIO_NUM 21
#define Y4_GPIO_NUM 19
#define Y3_GPIO_NUM 18
#define Y2_GPIO_NUM 5
#define VSYNC_GPIO_NUM 25
#define HREF_GPIO_NUM 23
#define PCLK_GPIO_NUM 22

WiFiClientSecure client;
HTTPClient http;   // kept alive between frames (no new HTTPS handshake each time)

WiFiClient mqttNet;
PubSubClient mqtt(mqttNet);
bool flashOn = false;
unsigned long lastMqttTry = 0;

void publishFlashState() {
  if (mqtt.connected()) mqtt.publish(TOPIC_CAMSTATE, flashOn ? "ON" : "OFF", true);
}

void setFlash(bool on) {
  flashOn = on;
  digitalWrite(FLASH_PIN, on ? HIGH : LOW);
  publishFlashState();
  Serial.printf("Flash %s\n", on ? "ON" : "OFF");
}

void onMqttMessage(char* topic, byte* payload, unsigned int len) {
  String cmd;
  for (unsigned int i = 0; i < len; i++) cmd += (char)payload[i];
  cmd.trim(); cmd.toUpperCase();
  if (cmd == "FLASH_ON") setFlash(true);
  else if (cmd == "FLASH_OFF") setFlash(false);
}

void maintainMqtt() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (!mqtt.connected()) {
    if (lastMqttTry != 0 && millis() - lastMqttTry < 10000UL) return;   // cuba setiap 10 s
    lastMqttTry = millis();
    String id = "qcam-" + String((uint32_t)(ESP.getEfuseMac() & 0xFFFFFF), HEX);
    if (mqtt.connect(id.c_str())) {
      mqtt.subscribe(TOPIC_CAM);
      publishFlashState();
      Serial.println("MQTT bersambung");
    } else {
      Serial.printf("MQTT gagal, rc=%d\n", mqtt.state());
    }
    return;
  }
  mqtt.loop();
}

bool tryWiFi(int idx) {
  const char* name = (idx == 0) ? HOME_SSID : (idx == 1) ? HOTSPOT_SSID : ENT_SSID;
  uint32_t had = (idx == 2) ? 20000UL : 10000UL;

  WiFi.disconnect();
  esp_wifi_sta_enterprise_disable();   // matikan mod enterprise sebelum tukar rangkaian
  delay(100);
  Serial.printf("Cuba sambung ke %s", name);

  if (idx == 0)      WiFi.begin(HOME_SSID, HOME_PASS);
  else if (idx == 1) WiFi.begin(HOTSPOT_SSID, HOTSPOT_PASS);
  else               WiFi.begin(ENT_SSID, WPA2_AUTH_PEAP, ENT_USER, ENT_USER, ENT_PASS);

  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < had) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  return WiFi.status() == WL_CONNECTED;
}

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false);
  WiFi.setSleep(false);   // lower latency

  int idx = 0;
  while (!tryWiFi(idx)) idx = (idx + 1) % 3;   // ulang sehingga berjaya

  Serial.printf("Tersambung ke %s | IP: %s\n",
                WiFi.SSID().c_str(), WiFi.localIP().toString().c_str());
}

bool initCamera() {
  camera_config_t c = {};
  c.ledc_channel = LEDC_CHANNEL_0;
  c.ledc_timer = LEDC_TIMER_0;
  c.pin_d0 = Y2_GPIO_NUM; c.pin_d1 = Y3_GPIO_NUM; c.pin_d2 = Y4_GPIO_NUM;
  c.pin_d3 = Y5_GPIO_NUM; c.pin_d4 = Y6_GPIO_NUM; c.pin_d5 = Y7_GPIO_NUM;
  c.pin_d6 = Y8_GPIO_NUM; c.pin_d7 = Y9_GPIO_NUM;
  c.pin_xclk = XCLK_GPIO_NUM; c.pin_pclk = PCLK_GPIO_NUM;
  c.pin_vsync = VSYNC_GPIO_NUM; c.pin_href = HREF_GPIO_NUM;
  c.pin_sccb_sda = SIOD_GPIO_NUM; c.pin_sccb_scl = SIOC_GPIO_NUM;
  c.pin_pwdn = PWDN_GPIO_NUM; c.pin_reset = RESET_GPIO_NUM;
  c.xclk_freq_hz = 20000000;
  c.pixel_format = PIXFORMAT_JPEG;
  c.frame_size = FRAME_SIZE;
  c.jpeg_quality = JPEG_QUALITY;
  c.fb_count = psramFound() ? 2 : 1;
  c.fb_location = psramFound() ? CAMERA_FB_IN_PSRAM : CAMERA_FB_IN_DRAM;
  c.grab_mode = CAMERA_GRAB_LATEST;
  if (esp_camera_init(&c) != ESP_OK) return false;

  sensor_t* s = esp_camera_sensor_get();
  if (FLIP_180) {            // 180 rotation = vertical flip + horizontal mirror
    s->set_vflip(s, 1);
    s->set_hmirror(s, 1);
  }
  return true;
}

void setup() {
  Serial.begin(115200);
  pinMode(FLASH_PIN, OUTPUT);
  digitalWrite(FLASH_PIN, LOW);                 // flash mati semasa boot
  if (!initCamera()) { Serial.println("Camera init failed"); delay(3000); ESP.restart(); }
  connectWiFi();
  client.setInsecure(); // skips cert check (simple). For production, use setCACert().

  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMqttMessage);
  mqtt.setKeepAlive(30);
  mqtt.setSocketTimeout(2);                     // jangan sekat siaran lama jika broker tidak dapat dicapai
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    http.end();                        // buang sambungan lama
    connectWiFi();
  }
  maintainMqtt();

  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) { delay(100); return; }

  if (!http.connected()) {
    http.end();
    http.setReuse(true);
    http.setTimeout(8000);
    http.begin(client, UPLOAD_URL);
  }
  http.addHeader("Content-Type", "image/jpeg");
  http.addHeader("x-api-key", API_KEY);
  int code = http.POST(fb->buf, fb->len);
  if (code != 200) {
    Serial.printf("Upload failed: %d  URL: %s\n", code, UPLOAD_URL);
    http.end();   // force reconnect next frame
  }
  esp_camera_fb_return(fb);
  if (FRAME_DELAY_MS > 0) delay(FRAME_DELAY_MS);
}
