// =========================================================
// 1. KONFIGURASI BLYNK (WAJIB DI BARIS PALING ATAS)
// =========================================================
#define BLYNK_TEMPLATE_ID   "YOUR_BLYNK_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "Room Monitor"
#define BLYNK_AUTH_TOKEN    "YOUR_BLYNK_AUTH_TOKEN"

#include <Arduino.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <ESP32Time.h>
#include <LiquidCrystal_I2C.h>
#include "DHT.h"
#include "FirebaseESP32.h"
#include "addons/TokenHelper.h"

// =========================================================
// 2. KONFIGURASI PIN HARDWARE (SESUAI diagram.json)
// =========================================================
#define DHT_PIN 12
#define DHT_TYPE DHT22
DHT dht(DHT_PIN, DHT_TYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2);

// =========================================================
// 3. KONFIGURASI WI-FI & FIREBASE
// =========================================================
#define WIFI_SSID     "Wokwi-GUEST"
#define WIFI_PASSWORD ""

#define USER_EMAIL    "YOUR_FIREBASE_EMAIL"
#define USER_PASSWORD "YOUR_FIREBASE_PASSWORD"
#define API_KEY       "YOUR_FIREBASE_WEB_API_KEY"
#define DATABASE_URL  "https://YOUR_PROJECT_ID-default-rtdb.asia-southeast1.firebasedatabase.app"

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

ESP32Time rtc(0);
BlynkTimer timer;

// Variabel global penyimpan hasil pembacaan terakhir
float lastTemp = NAN;
float lastHum  = NAN;
String lastStatus = "Unknown";

// =========================================================
// 4. KONEKSI WI-FI & FIREBASE
// =========================================================
void connectingWifi() {
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Menghubungkan ke WiFi");
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Connecting WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
  }

  Serial.println("\nWiFi Terhubung! IP: " + WiFi.localIP().toString());
  lcd.clear();
  lcd.print("WiFi Connected!");
  delay(1000);
}

void setUpFirebase() {
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  auth.user.email = USER_EMAIL;
  auth.user.password = USER_PASSWORD;
  config.token_status_callback = tokenStatusCallback;

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  Serial.print("Autentikasi Firebase");
  unsigned long start = millis();
  while ((auth.token.uid == "") && (millis() - start < 15000)) {
    Serial.print(".");
    delay(500);
  }

  lcd.clear();
  if (auth.token.uid != "") {
    Serial.println("\nFirebase Sign-In Berhasil! UID: " + String(auth.token.uid.c_str()));
    lcd.print("Firebase Ready!");
  } else {
    Serial.println("\nFirebase Auth Gagal! Cek Email/Pass/API Key.");
    lcd.print("Firebase Error!");
  }
  delay(1000);
  lcd.clear();
}

// =========================================================
// 5. TASK 1 (TIAP 3 DETIK): BACA SENSOR -> UPDATE LCD & BLYNK
// =========================================================
void updateLcdAndBlynk() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();

  if (isnan(t) || isnan(h)) {
    Serial.println("[ERROR] Gagal membaca DHT22!");
    lcd.setCursor(0, 0);
    lcd.print("Sensor Error!   ");
    return;
  }

  lastTemp = round(t * 10.0) / 10.0;
  lastHum  = round(h * 10.0) / 10.0;

  if (lastTemp > 30.0) {
    lastStatus = "Panas";
  } else if (lastTemp < 20.0) {
    lastStatus = "Dingin";
  } else {
    lastStatus = "Nyaman";
  }

  // Update LCD 16x2
  lcd.setCursor(0, 0);
  lcd.print("Temp: ");
  lcd.print(lastTemp, 1);
  lcd.print(" C     ");

  lcd.setCursor(0, 1);
  lcd.print("Hum : ");
  lcd.print(lastHum, 1);
  lcd.print("% ");
  lcd.print(lastStatus);
  lcd.print("  ");

  // Kirim ke Blynk
  if (Blynk.connected()) {
    Blynk.virtualWrite(V0, lastTemp);
    Blynk.virtualWrite(V1, lastHum);
    Serial.printf("[Blynk] Terkirim -> Temp=%.1f C | Hum=%.1f%% | Status=%s\n",
                  lastTemp, lastHum, lastStatus.c_str());
  } else {
    Serial.println("[Blynk] Belum terhubung...");
  }
}

// =========================================================
// 6. TASK 2 (TIAP 15 DETIK): CATAT LOG KE FIREBASE RTDB
// =========================================================
void logToFirebase() {
  if (isnan(lastTemp) || isnan(lastHum)) return;

  if (Firebase.ready()) {
    FirebaseJson timestamp;
    timestamp.add("date", rtc.getDay());
    timestamp.add("month", rtc.getMonth());
    timestamp.add("year", rtc.getYear());
    timestamp.add("hour", rtc.getHour(true));
    timestamp.add("minute", rtc.getMinute());
    timestamp.add("second", rtc.getSecond());
    timestamp.add("epoch", rtc.getEpoch());

    FirebaseJson sensorValues;
    sensorValues.add("temperature", lastTemp);
    sensorValues.add("humidity", lastHum);
    sensorValues.add("room_status", lastStatus);

    FirebaseJson climateData;
    climateData.add("zone", "Room Climate Monitor");
    climateData.add("sensor_type", "DHT22");
    climateData.add("timestamp", timestamp);
    climateData.add("sensor_value", sensorValues);

    if (Firebase.pushJSON(fbdo, "/room_climate_monitor", climateData)) {
      Serial.println("[Firebase] PASSED -> " + fbdo.dataPath());
    } else {
      Serial.println("[Firebase] FAILED -> " + fbdo.errorReason());
    }
  }
}

// =========================================================
// 7. SETUP & LOOP UTAMA
// =========================================================
void setup() {
  Serial.begin(115200);

  lcd.init();
  lcd.backlight();
  lcd.print("Init System...");

  dht.begin();
  rtc.setTime(0, 30, 8, 30, 11, 2026); // 30 Nov 2026, 08:30:00

  connectingWifi();
  setUpFirebase();

  Blynk.config(BLYNK_AUTH_TOKEN);
  Blynk.connect();

  // Jalankan pembacaan pertama langsung setelah setup selesai
  updateLcdAndBlynk();

  // Atur jadwal non-blocking
  timer.setInterval(3000L, updateLcdAndBlynk);  // LCD & Blynk tiap 3 detik
  timer.setInterval(15000L, logToFirebase);     // Firebase tiap 15 detik
  Serial.println("Sistem Dual-Cloud Siap!");
}

void loop() {
  Blynk.run();
  timer.run();
}