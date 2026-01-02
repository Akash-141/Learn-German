/*************************************************************
  POULTRY FARM MONITOR – FINAL WORKING CODE (Blynk 1.3.2)
  DHT11 + MQ-135 + SD Card + Google Sheets + Blynk IoT
*************************************************************/

#define BLYNK_PRINT Serial                     // এটা প্রথম লাইনে থাকতেই হবে

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <DHT.h>
#include <SD.h>
#include <SPI.h>
#include <HTTPClient.h>

// ================= NEW BLYNK 1.3.2 SETTINGS (এই ক্রমে লিখো) =================
#define BLYNK_TEMPLATE_ID       "TMPL6LFeE4Lfv"
#define BLYNK_TEMPLATE_NAME     "Poultry Monitization"
#define BLYNK_AUTH_TOKEN        "i6ElWh3ZYTUSiJkV9iwGHOUj6jydbbME"
#define BLYNK_FIRMWARE_VERSION  "1.0.0"

// ================= WiFi =================
const char* ssid     = "Ras2";
const char* password = "11112222";

// ================= Google Script =================
const String GOOGLE_SCRIPT_ID = "AKfycbxel9aE3qYM6LKxu7NZUQlISyKJmxvbTqOHiMAeyLzj1LOSzfVgA9cKFPEQvSLxl-sE";

// ================= Sensors =================
#define DHTPIN  15
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

#define MQ_PIN 34
#define SD_CS   5

BlynkTimer timer;

void sendData() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (isnan(t) || isnan(h)) t = h = 0.0;
  int nh3 = analogRead(MQ_PIN);

  String status = "GOOD";
  if (t > 35 || h > 85 || nh3 > 2500) status = "CRITICAL";
  else if (t > 32 || h > 75 || nh3 > 1800) status = "WARNING";

  Serial.printf("Temp: %.1f°C | Hum: %.1f%% | NH3: %d | %s\n", t, h, nh3, status.c_str());

  Blynk.virtualWrite(V0, t);
  Blynk.virtualWrite(V1, h);
  Blynk.virtualWrite(V2, nh3);
  Blynk.virtualWrite(V3, status);

  if (status == "CRITICAL")
    Blynk.logEvent("critical_alert", "Emergency! Temp/NH3 High!");

  // SD Card
  File file = SD.open("/poultry.csv", FILE_APPEND);
  if (file) {
    file.printf("%lu,%.1f,%.1f,%d,%s\n", millis()/1000, t, h, nh3, status.c_str());
    file.close();
  }

  // Google Sheets
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    String url = "https://script.google.com/macros/s/" + GOOGLE_SCRIPT_ID + "/exec";
    url += "?temp=" + String(t,1) + "&hum=" + String(h,1) + "&ammonia=" + nh3 + "&status=" + status;
    http.begin(url);
    http.GET();
    http.end();
  }
}

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("\n=== POULTRY MONITOR STARTING ===");

  dht.begin();
  SD.begin(SD_CS);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println("WiFi Connected");

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, password);

  timer.setInterval(15000L, sendData);
  Serial.println("ALL SYSTEMS READY!");
}

void loop() {
  Blynk.run();
timer.run();
}
