// ╔══════════════════════════════════════════════════════════════════╗
// ║   ESP32 — Sensor TDS → WaterIden Next.js + SQLite              ║
// ║   Kirim data via HTTP GET ke /api/kirim?tds=...                ║
// ╚══════════════════════════════════════════════════════════════════╝
//
// LIBRARY: WiFi.h & HTTPClient.h (built-in, tidak perlu install)
//
// WIRING SENSOR TDS:
//   VCC  → 3.3V ESP32
//   GND  → GND ESP32
//   AOUT → GPIO 34 (ADC1, input only)
//
// ──────────────────────────────────────────────────────────────────

#include <WiFi.h>
#include <HTTPClient.h>

// ════════════════════════════════════════════════════
// ❗ WAJIB DIISI
// ════════════════════════════════════════════════════
const char* WIFI_SSID     = "NAMA_WIFI_KAMU";
const char* WIFI_PASSWORD = "PASSWORD_WIFI_KAMU";
const char* SERVER_IP     = "192.168.18.19"; // IP laptop (cek: ipconfig)
const int   SERVER_PORT   = 3000;

// ════════════════════════════════════════════════════
// KONFIGURASI SENSOR
// ════════════════════════════════════════════════════
const int   TDS_PIN        = 34;
const float VREF           = 3.3;
const int   ADC_MAX        = 4095;
const float TDS_FACTOR     = 0.5;   // Sesuaikan jika pembacaan tidak akurat
const unsigned long SEND_INTERVAL = 5000; // 5 detik

// ════════════════════════════════════════════════════
// VARIABEL INTERNAL
// ════════════════════════════════════════════════════
unsigned long lastSendTime    = 0;
int consecutiveFailures       = 0;
const int MAX_FAILURES        = 5;
unsigned long totalPacketSent = 0;

// ────────────────────────────────────────────────────
// Baca TDS (rata-rata 10 sampel)
// ────────────────────────────────────────────────────
float readTDS() {
  int rawSum = 0;
  for (int i = 0; i < 10; i++) {
    rawSum += analogRead(TDS_PIN);
    delay(10);
  }
  float voltage = (rawSum / 10.0f / ADC_MAX) * VREF;
  float tds = (133.42f * pow(voltage, 3)
              - 255.86f * pow(voltage, 2)
              + 857.39f * voltage) * TDS_FACTOR;
  if (tds < 0) tds = 0;
  Serial.printf("[SENSOR] Voltage: %.3fV → TDS: %.1f ppm\n", voltage, tds);
  return tds;
}

// ────────────────────────────────────────────────────
// Kirim ke server: GET /api/kirim?tds=125.5
// Server merespons 200 "Data Terkirim"
// ────────────────────────────────────────────────────
bool sendTDS(float tds) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[HTTP]  ✗ Wi-Fi terputus");
    return false;
  }

  String url = String("http://") + SERVER_IP + ":" + SERVER_PORT
             + "/api/kirim?tds=" + String(tds, 1);
  Serial.println("[HTTP]  → " + url);

  HTTPClient http;
  http.begin(url);
  http.setTimeout(8000);

  int code = http.GET();

  if (code == 200) {
    totalPacketSent++;
    Serial.printf("[HTTP]  ✓ OK 200 | Total: %lu paket\n", totalPacketSent);
    http.end();
    consecutiveFailures = 0;
    return true;
  } else if (code > 0) {
    Serial.printf("[HTTP]  ! Status: %d\n", code);
  } else {
    Serial.printf("[HTTP]  ✗ Error: %s\n", http.errorToString(code).c_str());
  }

  http.end();
  consecutiveFailures++;
  return false;
}

// ────────────────────────────────────────────────────
// Koneksi Wi-Fi
// ────────────────────────────────────────────────────
void connectWiFi() {
  Serial.printf("\n[WiFi]  Menghubungkan ke '%s'", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int attempt = 0;
  while (WiFi.status() != WL_CONNECTED && attempt < 24) {
    delay(500); Serial.print("."); attempt++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n[WiFi]  ✓ Terhubung!");
    Serial.printf("[WiFi]  IP ESP32 : %s\n", WiFi.localIP().toString().c_str());
    Serial.printf("[WiFi]  Target   : http://%s:%d/api/kirim\n", SERVER_IP, SERVER_PORT);
  } else {
    Serial.println("\n[WiFi]  ✗ Gagal! Cek SSID/password.");
  }
}

// ════════════════════════════════════════════════════
// SETUP
// ════════════════════════════════════════════════════
void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("\n╔══════════════════════════════════╗");
  Serial.println("║   WaterIden TDS Monitor         ║");
  Serial.println("║   SQLite · No Cloud · LAN Only  ║");
  Serial.println("╚══════════════════════════════════╝");

  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);
  connectWiFi();

  Serial.println("\n[SYS]   Mulai monitoring...\n");
}

// ════════════════════════════════════════════════════
// LOOP
// ════════════════════════════════════════════════════
void loop() {
  unsigned long now = millis();

  if (now - lastSendTime >= SEND_INTERVAL) {
    lastSendTime = now;

    float tds = readTDS();
    bool ok   = sendTDS(tds);

    if (!ok && consecutiveFailures >= MAX_FAILURES) {
      Serial.println("[SYS]   Reconnect Wi-Fi...");
      WiFi.disconnect();
      delay(2000);
      connectWiFi();
      consecutiveFailures = 0;
    }
  }

  if (WiFi.status() != WL_CONNECTED) connectWiFi();
}
