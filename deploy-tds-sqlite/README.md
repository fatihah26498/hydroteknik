# WaterIden — Pemantau Kualitas Air TDS

Sistem monitoring kualitas air real-time menggunakan **ESP32 + Sensor TDS + Next.js + Firebase Firestore**.  
Komunikasi ESP32 ke web app dilakukan **langsung via Wi-Fi LAN lokal** — tanpa cloud pihak ketiga.

---

## Arsitektur Sistem

```
[Sensor TDS]
     │ analog voltage
     ▼
[ESP32 ADC]  ── konversi ppm ──►  [HTTP GET /api/kirim?tds=...]
                                          │
                           ┌─────────────┘
                           │  Wi-Fi LAN (1 jaringan)
                           ▼
                  [Next.js Server — laptop]
                           │
              ┌────────────┴────────────┐
              │                        │
       Firestore 'monitoring'   Firestore 'activities'
         (setiap kiriman)       (jika TDS ≥ 300 ppm)
              │
              ▼
     [Dashboard monitoring.html]
       polling setiap 2 detik
```

---

## Infrastruktur yang Dibutuhkan

### 1. Jaringan Wi-Fi
- ESP32 dan laptop harus terhubung ke **Wi-Fi yang sama**
- Cek IP laptop: `ipconfig` (Windows) atau `ip addr` (Linux/Mac)
- Isi `SERVER_IP` di kode ESP32 dengan IP tersebut

### 2. Sisi ESP32
| Komponen | Keterangan |
|---|---|
| `WiFi.h` | Built-in — konek ke Wi-Fi |
| `HTTPClient.h` | Built-in — kirim HTTP GET ke server |
| GPIO 34 | Pin sensor TDS (ADC1, input-only) |

### 3. Sisi Web (Next.js)
| Endpoint | Method | Fungsi |
|---|---|---|
| `/api/kirim` | GET `?tds=125.5` | Terima data dari ESP32 |
| `/api/kirim` | POST `{"tds":125.5}` | Alternatif via JSON |
| `/api/getdata` | GET | Data TDS terbaru |
| `/api/get_history` | GET | 24 data terakhir (chart) |
| `/api/get_activities` | GET | 5 log aktivitas terakhir |
| `/api/add_activity` | POST | Tambah log manual |

---

## Cara Setup

### 1. Konfigurasi Environment
Salin `.env.local` dan isi dengan kredensial Firebase kamu:

```bash
cp .env.local.example .env.local  # jika tersedia
```

Isi nilai berikut di `.env.local`:
```env
NEXT_PUBLIC_FIREBASE_API_KEY=...
NEXT_PUBLIC_FIREBASE_PROJECT_ID=...
FIREBASE_CLIENT_EMAIL=...
FIREBASE_PRIVATE_KEY="-----BEGIN PRIVATE KEY-----\n...\n-----END PRIVATE KEY-----\n"
```

### 2. Install & Jalankan Server
```bash
npm install
npm run dev
```

Server berjalan di `http://localhost:3000`  
Dashboard: `http://localhost:3000/monitoring`

### 3. Konfigurasi ESP32
Buka `esp32_wateriden.ino` di Arduino IDE, sesuaikan 3 nilai ini:

```cpp
const char* WIFI_SSID     = "NAMA_WIFI_KAMU";
const char* WIFI_PASSWORD = "PASSWORD_WIFI_KAMU";
const char* SERVER_IP     = "192.168.18.19";  // IP laptop kamu
```

Upload ke ESP32. Buka Serial Monitor (115200 baud).

---

## Logika Status TDS

| Nilai TDS | Status | Warna |
|---|---|---|
| 0 – 150 ppm | Layak Konsumsi | 🟢 Hijau |
| 151 – 299 ppm | Perlu Perhatian | 🟡 Kuning |
| ≥ 300 ppm | Tidak Layak | 🔴 Merah |

Jika TDS ≥ 300 ppm, sistem otomatis mencatat "Peringatan TDS Tinggi" di log aktivitas (maksimal 1x per 5 menit).

---

## Struktur Folder

```
deploy-clean/
├── src/app/api/
│   ├── kirim/route.ts          ← Endpoint utama ESP32 (GET + POST)
│   ├── getdata/route.ts        ← Data TDS terbaru
│   ├── get_history/route.ts    ← 24 data terakhir
│   ├── get_activities/route.ts ← Log aktivitas
│   └── add_activity/route.ts  ← Tambah log manual
├── src/lib/
│   ├── firebase.ts             ← Firebase Client SDK
│   └── firebase-admin.ts      ← Firebase Admin SDK (server)
├── public/
│   └── monitoring.html         ← Dashboard utama
├── esp32_wateriden.ino         ← Kode Arduino ESP32
├── next.config.js              ← Konfigurasi CORS
└── .env.local                  ← Kredensial Firebase
```

---

## Troubleshooting

| Masalah | Solusi |
|---|---|
| ESP32 gagal konek Wi-Fi | Cek SSID/password, pastikan 2.4GHz bukan 5GHz |
| HTTP error pada ESP32 | Cek IP laptop (`ipconfig`), pastikan server Next.js jalan |
| Dashboard tidak update | Cek Firebase kredensial di `.env.local` |
| TDS selalu 0 | Cek wiring sensor ke GPIO 34, cek `TDS_FACTOR` |
| CORS error di browser | Sudah ditangani di `next.config.js` |
