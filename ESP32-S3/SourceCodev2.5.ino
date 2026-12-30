#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP32Servo.h>
#include <time.h>

// ============================================================
//   WiFi
// ============================================================
const char* ssid = "BERC-House_2.4G";
const char* password = "NAKbersyukur";

WebServer server(80);

// ==========
// PORT IO
// ==========
#define PH_PIN 4
#define TURBIDITY_PIN 7
#define RELAY_PIN 2
#define SERVO_PIN 1
#define I2C_SDA 9
#define I2C_SCL 10
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

Servo feederServo;

// ======================
// IKON OLED (BITMAPP)
// ======================
// Ikon WiFi (8x8 pixel)
const unsigned char icon_wifi[] PROGMEM = {
  0x7E, 0x81, 0x3C, 0x42, 0x18, 0x00, 0x18, 0x00
};

// Ikon Air pH (16x16 pixel)
const unsigned char icon_drop[] PROGMEM = {
  0x01, 0x80, 0x03, 0xC0, 0x07, 0xE0, 0x0F, 0xF0, 
  0x1F, 0xF8, 0x3F, 0xFC, 0x3F, 0xFC, 0x7F, 0xFE, 
  0x7F, 0xFE, 0x7F, 0xFE, 0x7F, 0xFE, 0x3F, 0xFC, 
  0x1F, 0xF8, 0x0F, 0xF0, 0x03, 0xC0, 0x00, 0x00
};

// Ikon Gelombang Kekeruhan (16x16 pixel)
const unsigned char icon_wave[] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x18, 0x18, 0x3C, 0x3C, 
  0x66, 0x66, 0xC3, 0xC3, 0x00, 0x00, 0x18, 0x18, 
  0x3C, 0x3C, 0x66, 0x66, 0xC3, 0xC3, 0x00, 0x00, 
  0x00, 0x00, 0x00, 0x00
};

// ======================
// SISTEM SENSOR & MASA
// ======================
float VREF = 3.3; 
float phValue = 0.0;
int turbidityPercent = 0;
bool isPumpOn = false;

const char* ntpServer = "pool.ntp.org";
const long  gmtOffset_sec = 28800; // Malaysia GMT+8
const int   daylightOffset_sec = 0;

bool fedMorning = false;
bool fedEvening = false; 

// Pemasa Pintar (Non-Blocking)
unsigned long previousMillis = 0;
const long interval = 1000; 

// ===============
// INTERFACE APP
// ===============
String getHTML() {
  struct tm timeinfo;
  String liveTime = "Menunggu Masa NTP...";
  
  if (getLocalTime(&timeinfo)) {
    char buffer[40];
    int hour12 = timeinfo.tm_hour % 12;
    if (hour12 == 0) hour12 = 12;
    
    // Format Tarikh (DD/MM/YYYY)
    snprintf(buffer, sizeof(buffer), "%02d/%02d/%04d | %02d:%02d %s", 
             timeinfo.tm_mday, timeinfo.tm_mon + 1, timeinfo.tm_year + 1900,
             hour12, timeinfo.tm_min, timeinfo.tm_hour >= 12 ? "PM" : "AM");
    liveTime = String(buffer);
  }

  String html = "<!DOCTYPE html><html lang='ms'><head>";
  html += "<meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  
  // Auto-Refresh web setiap 1 saat
  html += "<meta http-equiv='refresh' content='1'>";
  
  html += "<title>QCare Aquaria</title>";
  html += "<link href='https://fonts.googleapis.com/css2?family=Poppins:wght@400;600&display=swap' rel='stylesheet'>";
  html += "<link href='https://cdnjs.cloudflare.com/ajax/libs/font-awesome/6.0.0/css/all.min.css' rel='stylesheet'>";
  
  html += "<style>";
  html += "body{background:#f1f5f9; font-family:'Poppins',sans-serif; color:#1e293b; margin:0; padding:20px; text-align:center;} ";
  html += ".card{background:#fff; border-radius:20px; padding:20px; margin-bottom:20px; box-shadow:0 4px 6px rgba(0,0,0,0.05);} ";
  html += ".title{color:#0ea5e9; margin-bottom:5px;} .time-badge{background:#e0f2fe; color:#0369a1; padding:8px 15px; border-radius:20px; font-size:14px; font-weight:600; display:inline-block; margin-bottom:20px;} ";
  html += ".grid{display:grid; grid-template-columns:1fr 1fr; gap:15px;} ";
  html += ".box{background:#f8fafc; padding:15px; border-radius:15px;} ";
  html += ".val{font-size:24px; font-weight:600; color:#0ea5e9; margin-top:5px;} ";
  html += ".btn{width:100%; padding:15px; border:none; border-radius:15px; font-size:16px; font-weight:600; color:#fff; cursor:pointer; margin-bottom:15px;} ";
  html += ".btn-feed{background:#10b981;} .btn-on{background:#0ea5e9;} .btn-off{background:#ef4444;} ";
  html += ".status{padding:15px; background:#f8fafc; border-radius:15px; margin-bottom:15px; font-weight:600;}";
  html += "</style></head><body>";

  html += "<h1 class='title'>QCare Aquaria</h1>";
  html += "<div class='time-badge'><i class='far fa-clock'></i> " + liveTime + "</div>";

  html += "<div class='card'><h3><i class='fas fa-droplet' style='color:#0ea5e9'></i> Kualiti Air</h3><br>";
  html += "<div class='grid'>";
  html += "<div class='box'>Tahap pH<div class='val'>" + String(phValue, 2) + "</div></div>";
  html += "<div class='box'>Kekeruhan<div class='val'>" + String(turbidityPercent) + "%</div></div>";
  html += "</div></div>";

  html += "<div class='card'><h3><i class='fas fa-sliders'></i> Kawalan Manual</h3><br>";
  html += "<a href='/feed'><button class='btn btn-feed'><i class='fas fa-fish'></i> Beri Makan Sekarang</button></a>";
  
  if(isPumpOn) {
    html += "<div class='status'>Status Pam: <span style='color:#10b981'>AKTIF</span></div>";
    html += "<a href='/pumpoff'><button class='btn btn-off'><i class='fas fa-power-off'></i> Tutup Pam</button></a>";
  } else {
    html += "<div class='status'>Status Pam: <span style='color:#ef4444'>REHAT</span></div>";
    html += "<a href='/pumpon'><button class='btn btn-on'><i class='fas fa-power-off'></i> Buka Pam</button></a>";
  }
  
  html += "</div></body></html>";

  return html;
}

// ===========
// WEBSERVER
// ===========
void handleRoot() { 
  server.send(200, "text/html", getHTML()); 
}

void handleFeed() { 
  Serial.println("Memberi ikan makan manual...");
  feederServo.write(90); delay(1000); feederServo.write(0);  
  server.sendHeader("Location", "/"); server.send(303); 
}

void handlePumpOn() { 
  digitalWrite(RELAY_PIN, HIGH); isPumpOn = true; 
  server.sendHeader("Location", "/"); server.send(303); 
}

void handlePumpOff() { 
  digitalWrite(RELAY_PIN, LOW); isPumpOn = false; 
  server.sendHeader("Location", "/"); server.send(303); 
}

// ============
// MAIN SETUP 
// ============
void setup() {
  delay(3000); 
  Serial.begin(115200);

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW); 
  
  feederServo.setPeriodHertz(50); 
  feederServo.attach(SERVO_PIN, 500, 2400); 
  feederServo.write(0); 

  Wire.begin(I2C_SDA, I2C_SCL); 
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("OLED gagal dijumpai"));
    for(;;);
  }
  display.clearDisplay(); display.setTextSize(1); display.setTextColor(WHITE);
  display.setCursor(10, 20); display.println("Menyambung WiFi..."); display.display();

  WiFi.begin(ssid, password);
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500); Serial.print("."); attempts++;
  }

  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

  server.on("/", handleRoot);
  server.on("/feed", handleFeed);
  server.on("/pumpon", handlePumpOn);
  server.on("/pumpoff", handlePumpOff);
  server.begin();
}

// ============
// MAIN LOOP 
// ============
void loop() {
  server.handleClient(); 
  unsigned long currentMillis = millis();

  // Kemas kini OLED setiap 1 Saat
  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;

    // BACAAN SENSOR 
    int turbRaw = analogRead(TURBIDITY_PIN);
    turbidityPercent = constrain(map(turbRaw, 133, 1285, 100, 0), 0, 100);

    float phVoltage = (analogRead(PH_PIN) / 4095.0) * VREF; 
    Serial.print("Voltan pH: ");
    Serial.println(phVoltage, 3); // Papar voltan di Serial Monitor
    
    // PEMBETULAN SINTAKS
    phValue = 3 * phVoltage;
    
    // AUTO PAM Air
    if (turbidityPercent > 50 && !isPumpOn) { 
      digitalWrite(RELAY_PIN, HIGH); 
      isPumpOn = true; 
      Serial.println("Air kotor. Pam automatik ON.");
    } 
    else if (turbidityPercent <= 30 && isPumpOn) { 
      digitalWrite(RELAY_PIN, LOW); 
      isPumpOn = false; 
      Serial.println("Air jernih. Pam automatik OFF.");
    }

    // AUTO MAKAN IKAN 8pg & 6ptg
    struct tm timeinfo;
    if (getLocalTime(&timeinfo)) {
      if (timeinfo.tm_hour == 8 && timeinfo.tm_min == 0 && !fedMorning) { 
        Serial.println("Makan Pagi Automatik!");
        feederServo.write(90); delay(1000); feederServo.write(0); fedMorning = true; 
      }
      if (timeinfo.tm_hour == 18 && timeinfo.tm_min == 0 && !fedEvening) { 
        Serial.println("Makan Petang Automatik!");
        feederServo.write(90); delay(1000); feederServo.write(0); fedEvening = true; 
      }
      if (timeinfo.tm_hour == 0) { 
        fedMorning = false; fedEvening = false; 
      }
    }

    // DISPLAY OLED
    display.clearDisplay();
    display.setTextSize(1);
  
  // 1. HEADER (Masa & Ikon WiFi)
  if (getLocalTime(&timeinfo)) {
    int hour12 = timeinfo.tm_hour % 12;
    if (hour12 == 0) hour12 = 12; 
    
    // PEMBETULAN SINTAKS
    const char* ampm = (timeinfo.tm_hour >= 12) ? "PM" : "AM";
    display.setCursor(0, 0);
    display.setTextColor(WHITE);
    display.printf("%02d:%02d %s", hour12, timeinfo.tm_min, ampm);
  } else {
    display.setCursor(0, 0);
    display.setTextColor(WHITE);
    display.print("Masa: --:--");
  }
  
  // Lukis Ikon WiFi di penjuru kanan & Garisan Pemisah
  display.drawBitmap(120, 0, icon_wifi, 8, 8, WHITE);
  display.drawLine(0, 10, 128, 10, WHITE);

  // 2. PAPARAN IP ADDRESS
  display.setCursor(0, 14);
  display.print("IP: ");
  display.print(WiFi.localIP());

  // 3. GRID SUSUNAN SENSOR (Kiri: pH, Kanan: Kekeruhan)
  // --- Ruangan Kiri (pH) ---
  display.drawBitmap(0, 26, icon_drop, 16, 16, WHITE); // Lukis Ikon
  display.setCursor(20, 26);
  display.print("pH");
  display.setCursor(20, 35);
  display.print(phValue, 1); // Papar 1 titik perpuluhan sahaja supaya kemas

  // --- Ruangan Kanan (Kekeruhan) ---
  display.drawBitmap(64, 26, icon_wave, 16, 16, WHITE); // Lukis Ikon
  display.setCursor(84, 26);
  display.print("Keruh");
  display.setCursor(84, 35);
  display.print(turbidityPercent);
  display.print("%");

  // 4. LENCANA STATUS PAM BAWAH (Modern Badge)
  if (isPumpOn) {
    // Kotak putih solid, tulisan hitam (Inverted)
    display.fillRoundRect(0, 46, 128, 18, 4, WHITE);
    display.setTextColor(BLACK); 
    display.setCursor(34, 51);
    display.print("PAM: AKTIF");
  } else {
    // Garis luar sahaja kotak rehat (Outline)
    display.drawRoundRect(0, 46, 128, 18, 4, WHITE);
    display.setTextColor(WHITE); 
    display.setCursor(34, 51);
    display.print("PAM: REHAT");
  }

  display.display();
  }
}