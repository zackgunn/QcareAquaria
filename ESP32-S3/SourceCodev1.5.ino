#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP32Servo.h>
#include <time.h>

// ==========================================
// 1. PENGATURAN WI-FI & RANGKAIAN
// ==========================================
const char* ssid = "BERC-House_2.4G";
const char* password = "NAKbersyukur";

WebServer server(80);

// ==========================================
// 2. PEMETAAN PIN (BERDASARKAN LITAR VERSI 3)
// ==========================================
#define PH_PIN 4
#define TURBIDITY_PIN 7
#define RELAY_PIN 2
#define SERVO_PIN 1
#define I2C_SDA 9
#define I2C_SCL 10

// ==========================================
// 3. PENGATURAN OLED & SERVO
// ==========================================
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

Servo feederServo;

// ==========================================
// 4. PEMBOLEH UBAH SISTEM & MASA (NTP)
// ==========================================
float VREF = 3.3; // Rujukan voltan 3.3V
float phValue = 0.0;
int turbidityPercent = 0;
bool isPumpOn = false;

const char* ntpServer = "pool.ntp.org";
const long  gmtOffset_sec = 28800; // Malaysia GMT+8 (8 jam * 3600 saat)
const int   daylightOffset_sec = 0;
bool hasFedToday = false; 

// Deklarasi awal fungsi servo
void feedFish();

// ==========================================
// 5. ANTARA MUKA WEB (HTML)
// ==========================================
String getHTML() {
  String html = "<!DOCTYPE html><html><head><meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">";
  html += "<title>QCare Aquaria Dashboard</title>";
  html += "<style>body{font-family:Arial;text-align:center;background-color:#f4f4f9;} ";
  html += ".card{background:white;padding:20px;margin:10px;border-radius:10px;box-shadow:2px 2px 10px rgba(0,0,0,0.1);} ";
  html += ".btn{padding:10px 20px;font-size:18px;border-radius:5px;border:none;color:white;cursor:pointer;margin:5px;} ";
  html += ".btn-feed{background-color:#28a745;} .btn-on{background-color:#007bff;} .btn-off{background-color:#dc3545;}";
  html += "</style></head><body>";
  html += "<h1>QCare Aquaria Dashboard</h1>";
  html += "<div class='card'><h2>Kualiti Air</h2>";
  html += "<p>Tahap pH: <b>" + String(phValue, 2) + "</b></p>";
  html += "<p>Kekeruhan: <b>" + String(turbidityPercent) + " %</b></p></div>";
  html += "<div class='card'><h2>Kawalan Manual</h2>";
  html += "<a href=\"/feed\"><button class=\"btn btn-feed\">Beri Makan</button></a>";
  if(isPumpOn) {
    html += "<p>Status Pam: AKTIF</p><a href=\"/pumpoff\"><button class=\"btn btn-off\">Tutup Pam</button></a>";
  } else {
    html += "<p>Status Pam: REHAT</p><a href=\"/pumpon\"><button class=\"btn btn-on\">Buka Pam</button></a>";
  }
  html += "</div></body></html>";
  return html;
}

// Fungsi Rutin Pelayan Web
void handleRoot() { server.send(200, "text/html", getHTML()); }
void handleFeed() { feedFish(); server.sendHeader("Location", "/"); server.send(303); }
void handlePumpOn() { digitalWrite(RELAY_PIN, HIGH); isPumpOn = true; server.sendHeader("Location", "/"); server.send(303); }
void handlePumpOff() { digitalWrite(RELAY_PIN, LOW); isPumpOn = false; server.sendHeader("Location", "/"); server.send(303); }

// Fungsi Menggerakkan Servo Makanan (SUDUT 90 DARJAH)
void feedFish() {
  Serial.println("Memberi ikan makan...");
  feederServo.write(90); // Buka penutup ke 90 darjah
  delay(1000);           // Tunggu 1 saat makanan jatuh
  feederServo.write(0);  // Kembali semula ke posisi asal (0 darjah)
}

// ==========================================
// 6. SETUP UTAMA
// ==========================================
void setup() {
  Serial.begin(115200);

  // A. Setup Pin Relay & Servo
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW); // Matikan pam pada mulanya
  
  feederServo.setPeriodHertz(50); // Standard servo 50Hz
  feederServo.attach(SERVO_PIN, 500, 2400); 
  feederServo.write(0); // Tetapkan posisi awal servo pada 0 darjah

  // B. Setup I2C Khusus & OLED
  Wire.begin(I2C_SDA, I2C_SCL); 
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("OLED gagal dijumpai"));
    for(;;);
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(10, 20);
  display.println("Menyambung WiFi...");
  display.display();

  // C. Setup Wi-Fi (SISTEM TIMEOUT - TIDAK AKAN HANG)
  WiFi.begin(ssid, password);
  int attempts = 0;
  
  // Cuba sambung selama 10 saat sahaja (20 cubaan x 500ms)
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  display.clearDisplay();
  display.setCursor(0, 20);
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi Berjaya Disambung!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
    display.println("WiFi Disambung!");
  } else {
    Serial.println("\nWiFi Gagal Disambung! Meneruskan boot...");
    display.println("WiFi Gagal!");
    display.setCursor(0, 40);
    display.println("Litar berjalan manual");
  }
  display.display();
  delay(1500); // Tunjuk status WiFi sekejap sebelum masuk ke menu utama

  // D. Setup Waktu Internet
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

  // E. Mulakan Pelayan Web
  server.on("/", handleRoot);
  server.on("/feed", handleFeed);
  server.on("/pumpon", handlePumpOn);
  server.on("/pumpoff", handlePumpOff);
  server.begin();
}

// ==========================================
// 7. LOOP UTAMA (BERULANG)
// ==========================================
void loop() {
  server.handleClient(); // Dengar permintaan web

  // A. BACAAN SENSOR (Dilancarkan untuk rujukan 3.3V)
  int phRaw = analogRead(PH_PIN);
  int turbRaw = analogRead(TURBIDITY_PIN);

  // Tukar nilai mentah (0-4095) kepada Voltan (0.0V - 3.3V)
  float phVoltage = (phRaw / 4095.0) * VREF;
  float turbVoltage = (turbRaw / 4095.0) * VREF;

  // Formula Asas pH (Kalibrasi offset mengikut cecair penimbal kelak)
  phValue = 3.5 * phVoltage; 

  // Formula Kekeruhan: Tukar nilai mentah kepada Peratusan %
  turbidityPercent = map(turbRaw, 0, 4095, 100, 0); 
  if (turbidityPercent < 0) turbidityPercent = 0;
  if (turbidityPercent > 100) turbidityPercent = 100;

  // B. LOGIK AUTO PAM (Jika kekeruhan > 50%)
  if (turbidityPercent > 50 && !isPumpOn) {
    digitalWrite(RELAY_PIN, HIGH);
    isPumpOn = true;
    Serial.println("Air kotor. Pam air dihidupkan automatik.");
  } else if (turbidityPercent <= 30 && isPumpOn) {
    digitalWrite(RELAY_PIN, LOW);
    isPumpOn = false;
    Serial.println("Air kembali jernih. Pam dimatikan.");
  }

  // C. LOGIK AUTO MAKAN IKAN (Jam 8:00 Pagi)
  struct tm timeinfo;
  if (getLocalTime(&timeinfo)) {
    int currentHour = timeinfo.tm_hour; // Kekal 24 jam untuk ketepatan logik jadual
    int currentMin = timeinfo.tm_min;

    if (currentHour == 8 && currentMin == 0) {
      if (!hasFedToday) {
        feedFish();
        hasFedToday = true;
      }
    }
    // Reset status pemakanan pada jam 12 tengah malam
    if (currentHour == 0) {
      hasFedToday = false; 
    }
  }

  // D. KEMAS KINI PAPARAN OLED
  display.clearDisplay();
  
  display.setCursor(0, 0);
  display.print("IP: ");
  display.println(WiFi.localIP());

  display.setCursor(0, 16);
  display.print("Tahap pH: ");
  display.println(phValue, 2);

  display.setCursor(0, 28);
  display.print("Kekeruhan: ");
  display.print(turbidityPercent);
  display.println(" %");

  display.setCursor(0, 40);
  display.print("Pam: ");
  display.println(isPumpOn ? "AKTIF" : "REHAT");
  
  // Tunjuk Masa (Format 12 Jam AM/PM)
  if (getLocalTime(&timeinfo)) {
    int hour12 = timeinfo.tm_hour % 12;
    if (hour12 == 0) hour12 = 12; // 00:00 atau 12:00 tengah hari ditukar kepada 12
    const char* ampm = (timeinfo.tm_hour >= 12) ? "PM" : "AM";

    display.setCursor(0, 52);
    display.printf("Masa: %02d:%02d %s", hour12, timeinfo.tm_min, ampm);
  }

  display.display();

  delay(1000); // Tunggu 1 saat sebelum kitaran seterusnya
}