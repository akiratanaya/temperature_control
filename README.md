# ESP32 Temperature Control

Firmware pengendali suhu berbasis ESP32 dengan kontrol PID (time-proportioning ke SSR), tampilan LCD 16x2 I2C, tombol fisik, penyimpanan NVS, dan web dashboard lokal lewat WiFi Access Point.

Dibuat untuk Project #2 Sistem Mikroprosesor oleh Randall S. & Akira Kenji T.

## Arsitektur

```mermaid
flowchart LR
    SENSOR["Sensor suhu"] --> CTRL
    BTN["Tombol UP / DOWN"] --> BUTTON
    subgraph C1["Core 1"]
        CTRL["ControlTask<br/>PID"]
        BUTTON["ButtonTask"]
    end
    STATE[("State bersama<br/>mutex")]
    subgraph C0["Core 0"]
        DISP["DisplayTask"]
        NET["NetworkTask"]
    end
    CTRL <--> STATE
    BUTTON --> STATE
    STATE --> DISP --> LCD["LCD 16x2"]
    STATE <--> NET <--> WEB["Web dashboard"]
    NET --> NVS[("NVS flash")]
    CTRL --> SSR["SSR heater"]
```

---

## Spesifikasi & Pinout

Board target: `esp32doit-devkit-v1` (Arduino framework via PlatformIO).

| Komponen | Pin ESP32 | Keterangan |
| --- | --- | --- |
| Sensor suhu (ADC) | GPIO 34 | Lewat voltage divider 1:2, batas aman pin 2300 mV |
| LCD 16x2 I2C (SDA) | GPIO 21 | Alamat I2C `0x27` |
| LCD 16x2 I2C (SCL) | GPIO 22 | Alamat I2C `0x27` |
| Tombol UP | GPIO 25 | `INPUT_PULLDOWN`, naikkan setpoint +0.5 °C |
| Tombol DOWN | GPIO 26 | `INPUT_PULLDOWN`, turunkan setpoint -0.5 °C |
| SSR Relay | GPIO 27 | Active HIGH |

Semua konfigurasi pin, batas suhu, konstanta kalibrasi, dan kredensial AP ada di [include/config.h](include/config.h).

## Cara Kerja Singkat

Sistem dibagi ke 4 task FreeRTOS di dua core ESP32 dan disinkronkan dengan mutex:

- **Core 1**
  - `ControlTask` (prioritas 3): membaca sensor tiap 2 detik (rata-rata 16 sampel), mengonversi tegangan ke suhu menggunakan kurva fitting eksponensial, menghitung output PID, dan mengatur duty cycle SSR dengan jendela waktu 5 detik (eksekusi loop 20 ms). Jika sensor tidak terbaca valid atau suhu mencapai `>= 95.0 °C`, pemanas langsung dimatikan.
  - `ButtonTask` (prioritas 2): membaca tombol UP/DOWN dengan debounce 40 ms untuk mengubah setpoint di rentang 25.0–90.0 °C.
- **Core 0**
  - `DisplayTask` (prioritas 1): memperbarui status suhu, setpoint, dan output di LCD tiap 200 ms.
  - `NetworkTask` (prioritas 1): melayani HTTP request web dashboard dan melakukan commit perubahan setpoint ke NVS Flash setelah tombol idle selama 2 detik agar flash tidak cepat aus.

### Parameter Default

- Setpoint awal: `75.0 °C`
- PID default: `Kp = 250.0`, `Ki = 4.0`, `Kd = 50.0` (tersimpan di NVS dan bisa diubah lewat web)
- Time-proportioning window: `5000 ms`

## Build & Upload

Proyek ini menggunakan PlatformIO. Pastikan PlatformIO CLI atau ekstensi VS Code sudah terpasang.

```bash
# Build firmware
pio run

# Upload ke ESP32
pio run --target upload

# Buka serial monitor (115200 bps)
pio device monitor
```

Dependensi library (otomatis diunduh oleh PlatformIO):
- `marcoschwartz/LiquidCrystal_I2C @ ^1.1.4`
- `br3ttb/PID @ ^1.2.1`

## Web Dashboard & Endpoint

Saat menyala, ESP32 membuat Access Point sendiri (tanpa router):

- **SSID**: `ESP32-TempControl`
- **Password**: `12345678`
- **Alamat**: `http://tempcontrol.local` (mDNS) atau IP AP ESP32 (default `192.168.4.1`)

Endpoint yang tersedia:
- `GET /` — halaman dashboard monitoring & pengaturan
- `GET /api/status` — data pembacaan suhu, setpoint, status heater, dan ADC
- `GET /api/setpoint` & `POST /api/setpoint` — baca atau ubah setpoint
- `GET /api/pid` & `POST /api/pid` — baca atau ubah parameter `Kp`, `Ki`, `Kd`

## Struktur Direktori

- `include/` — header konfigurasi (`config.h`) dan deklarasi modul
- `src/` — implementasi `main.cpp`, sensor, PID, storage NVS, display, dan web server
- `docs/` — dokumen proyek dan gambar referensi
- `platformio.ini` — konfigurasi board dan library PlatformIO
