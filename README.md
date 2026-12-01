# 🌿 Kopi Greenhouse Aircontrol — IoT Firmware

> **IoT firmware for NodeMCU (ESP8266) that continuously monitors temperature and humidity inside a coffee plant greenhouse and periodically reports sensor data to a remote web server via HTTP POST.**

---

## 📑 Table of Contents

- [Overview](#overview)
- [System Architecture](#system-architecture)
- [Hardware Requirements](#hardware-requirements)
- [Pin Configuration](#pin-configuration)
- [Project Workflow](#project-workflow)
- [LED Indicator Guide](#led-indicator-guide)
- [Data Transmission](#data-transmission)
- [Project Structure](#project-structure)
- [Dependencies & Libraries](#dependencies--libraries)
- [Getting Started](#getting-started)
- [Configuration](#configuration)
- [Serial Monitor Output](#serial-monitor-output)
- [License](#license)

---

## Overview

**Kopi Greenhouse Aircontrol IoT** is an embedded firmware project built for the **NodeMCU v2 (ESP8266)** microcontroller. It is part of a larger smart greenhouse monitoring system called **IQACS (Intelligent Quality & Automated Control System) Kopi Nursery**, specifically designed to ensure optimal environmental conditions for coffee plant cultivation.

The firmware reads **temperature** and **humidity** from a **DHT21 sensor** every loop cycle and transmits that data to a remote server every **60 seconds** via HTTP POST requests over a Wi-Fi connection. Visual status feedback is provided through a **3-color LED indicator system** (Red, Blue, Green).

This device serves as the **environmental data collection node**, sending sensor readings to the backend API which stores, processes, and exposes the data to the mobile and web dashboard applications.

---

## System Architecture

```text
┌────────────────────────────────────────────────────┐
│            Coffee Greenhouse Environment            │
│                                                    │
│   ┌──────────────┐     ┌──────────────────────┐   │
│   │  DHT21       │────▶│  NodeMCU v2 (ESP8266) │   │
│   │  Sensor      │     │                      │   │
│   │ (Temp + Hum) │     │  - Read sensor data  │   │
│   └──────────────┘     │  - Connect to Wi-Fi  │   │
│                        │  - Send HTTP POST    │   │
│   ┌──────────────┐     │  - LED status        │   │
│   │  Relay       │────▶│    indicators        │   │
│   │  (D6)        │     └──────────┬───────────┘   │
│   └──────────────┘                │                │
└───────────────────────────────────┼────────────────┘
                                    │ Wi-Fi (HTTP POST)
                                    ▼
                    ┌───────────────────────────────┐
                    │  Remote Web Server             │
                    │  is4ac-nursery.research-ai... │
                    │                               │
                    │  POST /temperature_data.php   │
                    │  POST /humidity_data.php      │
                    └───────────────────────────────┘
```

---

## Hardware Requirements

| Component | Specification |
|-----------|--------------|
| Microcontroller | NodeMCU v2 (ESP8266) |
| Temperature & Humidity Sensor | DHT21 (AM2301) |
| Gas Sensor (reserved) | MQ series (Analog, A0) |
| Relay Module | Single channel relay (5V) |
| LED Indicators | Red, Blue, Green (standard 5mm) |
| Power Supply | 5V via USB or external adapter |
| Wi-Fi Network | 2.4 GHz IEEE 802.11 b/g/n |

---

## Pin Configuration

| NodeMCU Pin | Connected To | Role |
|-------------|-------------|------|
| `D7` | DHT21 Data Pin | Temperature & Humidity Sensor |
| `A0` | MQ Sensor | Gas/Air Quality (reserved) |
| `D6` | Relay Module | Actuator Control |
| `D1` | Red LED | Status Indicator — Error / Startup |
| `D2` | Blue LED | Status Indicator — Wi-Fi / Sensor Error |
| `D5` | Green LED | Status Indicator — Data Sent OK |
| `LED_BUILTIN` | Internal LED | Board-level status |

---

## Project Workflow

The firmware follows this execution flow:

### 1. Boot & Initialization (`setup()`)

- Serial monitor is initialized at `115200` baud rate.
- DHT21 sensor is started.
- All GPIO pins are configured (OUTPUT/INPUT).
- **Internal LED** (`LED_BUILTIN`, active-low) turns ON during boot.
- **Red LED** is turned ON to indicate startup.
- Device attempts to connect to the configured Wi-Fi network (with a 20s timeout so boot does not hang indefinitely).
- While connecting, the **Blue LED blinks** to signal a pending connection attempt.
- Upon successful connection, **Blue LED stays ON** and the IP address is printed to the Serial monitor.
- **Internal LED turns OFF** (`HIGH`) to confirm boot is complete.

### 2. Main Loop (`loop()`)

The following steps are executed repeatedly:

```text
┌──────────────────────────────────────────────────────┐
│                   MAIN LOOP                          │
│                                                      │
│  1. Check Wi-Fi & auto-reconnect if disconnected     │
│  2. Read DHT21 sensor (temperature + humidity)       │
│  3. Wait 2 seconds                                   │
│  4. Show sensor error (if DHT21 read failed)         │
│  5. If DHT21 OK → Check 60s interval timer           │
│       └── If 60s elapsed:                            │
│             ├── HTTPS POST temperature (X-API-Key)   │
│             ├── Flash Green LED if HTTP 2xx (else Red)│
│             ├── HTTPS POST humidity (X-API-Key)      │
│             └── Flash Green LED if HTTP 2xx (else Red)│
└──────────────────────────────────────────────────────┘
```

### 3. Sensor Reading (`readDHT21()`)

- Calls `dht.readHumidity()` and `dht.readTemperature()`.
- Validates data — if NaN is returned, sets `DHTCondition = false` and prints an error to the serial monitor.
- On success, sets `DHTCondition = true` and prints the values.

### 4. Data Transmission (`sendDataHandle()`)

- Verifies Wi-Fi is connected before sending.
- Constructs a URL-encoded POST body: `id_alat=<device_id>&nilai=<sensor_value>`.
- Opens a TLS/HTTPS connection via `BearSSL::WiFiClientSecure` and sends `X-API-Key` header.
- Checks the HTTP response code (`2xx`) and prints the response payload to the Serial monitor.

### 5. Interval Timer

- Uses `millis()` with a non-blocking interval check (`60000 ms = 1 minute`).
- Ensures data is sent once per minute without blocking other operations.

---

## LED Indicator Guide

| LED Color | State | Meaning |
|-----------|-------|---------|
| 🔴 Red | ON (Solid) | Device startup / Normal operation standby |
| 🔵 Blue | Blinking | Connecting to Wi-Fi |
| 🔵 Blue | ON (Solid) | Successfully connected to Wi-Fi |
| 🔵 Blue + 🔴 Red | Both Blinking (4x) | DHT21 sensor read failure |
| 🟢 Green | Flashing briefly | Data successfully sent to server (`HTTP 2xx`) |
| 🔴 Red | Blinking (2x) | HTTP POST failed or Wi-Fi disconnected |

---

## Data Transmission

Data is sent via **HTTP POST** to the remote server endpoints below.

### Endpoints

| Data Type | URL |
|-----------|-----|
| Temperature | `https://is4ac-nursery.research-ai.my.id/public/temperature_data.php` |
| Humidity | `https://is4ac-nursery.research-ai.my.id/public/humidity_data.php` |

### POST Body Format

```text
id_alat=1&nilai=27.50
```

| Field | Type | Description |
|-------|------|-------------|
| `id_alat` | Integer | Device identifier (currently set to `1`) |
| `nilai` | Float (2 decimals) | Sensor reading value |

---

## Project Structure

```text
kopi-greenhouse-aircontrol-iot/
├── src/
│   └── main.cpp               # Main firmware source code
├── include/
│   ├── README                 # PlatformIO include directory info
│   └── secrets.example.h      # Template for Wi-Fi, API key & endpoint config
├── public/
│   ├── config.example.php     # Template for DB & API key config
│   ├── config.php             # Config loader & DB connection helper
│   ├── ingest.php             # Shared POST validation & MySQL insert helper
│   ├── temperature_data.php   # Temperature ingestion endpoint
│   ├── humidity_data.php      # Humidity ingestion endpoint
│   └── amonia_data.php        # Ammonia ingestion endpoint (reserved)
├── lib/
│   └── README                 # PlatformIO private libraries info
├── test/                      # PlatformIO test directory
├── platformio.ini             # PlatformIO project configuration
├── .gitignore
└── README.md
```

---

## Dependencies & Libraries

| Library | Version | Purpose |
|---------|---------|---------|
| [Adafruit DHT Sensor Library](https://github.com/adafruit/DHT-sensor-library) | `^1.4.6` | Reading DHT21 temperature and humidity |
| `ESP8266WiFi` | Built-in | Wi-Fi connection management |
| `ESP8266HTTPClient` | Built-in | HTTP POST requests to the server |
| `Adafruit_Sensor` | Dependency of DHT | Unified sensor abstraction layer |

---

## Getting Started

### Prerequisites

- [PlatformIO IDE](https://platformio.org/) (VS Code extension or standalone)
- NodeMCU v2 board
- DHT21 sensor wired to `D7`
- Active Wi-Fi network (2.4 GHz)
- USB cable (for flashing)

### Steps

1. **Clone the repository:**

   ```bash
   git clone https://github.com/agungkurniawanid/kopi-greenhouse-aircontrol-iot.git
   cd kopi-greenhouse-aircontrol-iot
   ```

2. **Open in PlatformIO (VS Code):**
   - Open the project folder in VS Code.
   - PlatformIO will auto-detect `platformio.ini` and install dependencies.

3. **Configure your Wi-Fi and server (see [Configuration](#configuration)).**

4. **Build & Upload:**

   ```bash
   pio run --target upload
   ```

   Or use the PlatformIO toolbar buttons (✓ Build → → Upload).

5. **Monitor serial output:**

   ```bash
   pio device monitor --baud 115200
   ```

---

## Configuration

Before uploading firmware, copy `include/secrets.example.h` to `include/secrets.h` (gitignored) and update your values:

```cpp
#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"

#define DEVICE_ID 1
#define API_KEY "CHANGE_ME_API_KEY"

#define URL_TEMPERATURE "https://your-server.com/public/temperature_data.php"
#define URL_HUMIDITY "https://your-server.com/public/humidity_data.php"
```

For the PHP backend, copy `public/config.example.php` to `public/config.local.php` (gitignored) or set environment variables (`DB_HOST`, `DB_USER`, `DB_PASS`, `DB_NAME`, `DB_PORT`, `API_KEY`) with the matching `API_KEY`.

> ⚠️ **Note:** `upload_port` in `platformio.ini` is commented out so PlatformIO auto-detects the USB port. Uncomment and set it manually if needed:
>
> ```ini
> ; upload_port = COM3   ; Change to your actual COM port (e.g., COM5, /dev/ttyUSB0)
> ```

---

## Serial Monitor Output

Typical output when running normally:

```text
Start Program
Connecting to : SSID13
....
Connected to WiFi network with IP Address: 192.168.1.xx

Run Loop Program
humidity :85.30
temperature :27.50
AllSensor OK
https://is4ac-nursery.research-ai.my.id/public/temperature_data.php
id_alat=1&nilai=27.50
{"status":"success","message":"Data saved"}
https://is4ac-nursery.research-ai.my.id/public/humidity_data.php
id_alat=1&nilai=85.30
{"status":"success","message":"Data saved"}
```

---

## License

This project is developed by **Inovokasi 2024** and is part of the **IQACS Kopi Nursery** research system.

---

<!-- cspell:disable -->

## 🌿 Kopi Greenhouse Aircontrol — Firmware IoT

> **Firmware IoT untuk NodeMCU (ESP8266) yang secara berkala memantau suhu dan kelembaban di dalam greenhouse tanaman kopi serta mengirimkan data sensor ke server web secara otomatis melalui HTTP POST.**

---

## 📑 Daftar Isi

- [Gambaran Umum](#gambaran-umum)
- [Arsitektur Sistem](#arsitektur-sistem)
- [Kebutuhan Hardware](#kebutuhan-hardware)
- [Konfigurasi Pin](#konfigurasi-pin)
- [Alur Kerja Project](#alur-kerja-project)
- [Panduan Indikator LED](#panduan-indikator-led)
- [Transmisi Data](#transmisi-data)
- [Struktur Project](#struktur-project)
- [Dependensi & Library](#dependensi--library)
- [Cara Memulai](#cara-memulai)
- [Konfigurasi](#konfigurasi)
- [Output Serial Monitor](#output-serial-monitor)

---

## Gambaran Umum

**Kopi Greenhouse Aircontrol IoT** adalah project firmware embedded yang dibangun untuk mikrokontroler **NodeMCU v2 (ESP8266)**. Project ini merupakan bagian dari sistem monitoring greenhouse cerdas bernama **IQACS (Intelligent Quality & Automated Control System) Kopi Nursery**, yang dirancang khusus untuk menjaga kondisi lingkungan yang optimal bagi pertumbuhan tanaman kopi.

Firmware ini membaca data **suhu** dan **kelembaban** dari **sensor DHT21** di setiap siklus loop, kemudian mengirimkan data tersebut ke server jarak jauh setiap **60 detik** melalui permintaan HTTP POST menggunakan koneksi Wi-Fi. Umpan balik status visual diberikan melalui **sistem indikator LED 3 warna** (Merah, Biru, Hijau).

Perangkat ini berfungsi sebagai **node pengumpul data lingkungan**, mengirimkan pembacaan sensor ke API backend yang menyimpan, memproses, dan mengekspos data ke aplikasi dashboard mobile maupun web.

---

## Arsitektur Sistem

```text
┌────────────────────────────────────────────────────┐
│            Lingkungan Greenhouse Kopi               │
│                                                    │
│   ┌──────────────┐     ┌──────────────────────┐   │
│   │  Sensor      │────▶│  NodeMCU v2 (ESP8266) │   │
│   │  DHT21       │     │                      │   │
│   │ (Suhu + Hum) │     │  - Baca data sensor  │   │
│   └──────────────┘     │  - Hubung ke Wi-Fi   │   │
│                        │  - Kirim HTTP POST   │   │
│   ┌──────────────┐     │  - Indikator LED     │   │
│   │  Relay       │────▶│    status            │   │
│   │  (D6)        │     └──────────┬───────────┘   │
│   └──────────────┘                │                │
└───────────────────────────────────┼────────────────┘
                                    │ Wi-Fi (HTTP POST)
                                    ▼
                    ┌───────────────────────────────┐
                    │  Server Web Jarak Jauh         │
                    │  is4ac-nursery.research-ai... │
                    │                               │
                    │  POST /temperature_data.php   │
                    │  POST /humidity_data.php      │
                    └───────────────────────────────┘
```

---

## Kebutuhan Hardware

| Komponen | Spesifikasi |
|----------|------------|
| Mikrokontroler | NodeMCU v2 (ESP8266) |
| Sensor Suhu & Kelembaban | DHT21 (AM2301) |
| Sensor Gas (cadangan) | Seri MQ (Analog, A0) |
| Modul Relay | Relay 1 channel (5V) |
| LED Indikator | Merah, Biru, Hijau (standar 5mm) |
| Catu Daya | 5V via USB atau adaptor eksternal |
| Jaringan Wi-Fi | 2.4 GHz IEEE 802.11 b/g/n |

---

## Konfigurasi Pin

| Pin NodeMCU | Terhubung Ke | Fungsi |
|-------------|-------------|--------|
| `D7` | Pin Data DHT21 | Sensor Suhu & Kelembaban |
| `A0` | Sensor MQ | Kualitas Udara/Gas (cadangan) |
| `D6` | Modul Relay | Kontrol Aktuator |
| `D1` | LED Merah | Indikator — Error / Startup |
| `D2` | LED Biru | Indikator — Wi-Fi / Error Sensor |
| `D5` | LED Hijau | Indikator — Data Terkirim OK |
| `LED_BUILTIN` | LED Internal | Status level papan |

---

## Alur Kerja Project

Firmware mengikuti alur eksekusi berikut:

### 1. Boot & Inisialisasi (`setup()`)

- Serial monitor diinisialisasi pada baud rate `115200`.
- Sensor DHT21 diaktifkan.
- Semua pin GPIO dikonfigurasi (OUTPUT/INPUT).
- **LED Internal** (`LED_BUILTIN`, active-low) menyala selama proses boot.
- **LED Merah** dinyalakan sebagai tanda startup.
- Perangkat mencoba terhubung ke jaringan Wi-Fi yang dikonfigurasi (dengan timeout 20 detik agar boot tidak macet permanen).
- Selama proses koneksi, **LED Biru berkedip** sebagai tanda upaya koneksi.
- Jika berhasil terhubung, **LED Biru menyala solid** dan IP address ditampilkan di Serial monitor.
- **LED Internal mati** (`HIGH`) sebagai tanda boot selesai.

### 2. Loop Utama (`loop()`)

Langkah-langkah berikut dijalankan berulang:

```text
┌──────────────────────────────────────────────────────┐
│                   LOOP UTAMA                         │
│                                                      │
│  1. Cek Wi-Fi & auto-reconnect jika terputus         │
│  2. Baca sensor DHT21 (suhu + kelembaban)            │
│  3. Tunggu 2 detik                                   │
│  4. Tampilkan error sensor (jika DHT21 gagal baca)   │
│  5. Jika DHT21 OK → Cek timer interval 60 detik      │
│       └── Jika 60 detik berlalu:                     │
│             ├── HTTPS POST suhu (header X-API-Key)   │
│             ├── Kilat LED Hijau jika 2xx (else Merah)│
│             ├── HTTPS POST kelembaban (X-API-Key)    │
│             └── Kilat LED Hijau jika 2xx (else Merah)│
└──────────────────────────────────────────────────────┘
```

### 3. Pembacaan Sensor (`readDHT21()`)

- Memanggil `dht.readHumidity()` dan `dht.readTemperature()`.
- Memvalidasi data — jika NaN dikembalikan, mengatur `DHTCondition = false` dan mencetak error ke serial monitor.
- Jika berhasil, mengatur `DHTCondition = true` dan mencetak nilainya.

### 4. Transmisi Data (`sendDataHandle()`)

- Memastikan Wi-Fi terhubung sebelum mengirim data.
- Membuat body POST berformat URL-encoded: `id_alat=<device_id>&nilai=<nilai_sensor>`.
- Membuka koneksi TLS/HTTPS via `BearSSL::WiFiClientSecure` dan menyertakan header `X-API-Key`.
- Memvalidasi kode status HTTP (`2xx`) dan mencetak payload respons ke Serial monitor.

### 5. Timer Interval

- Menggunakan `millis()` dengan pengecekan interval non-blocking (`60000 ms = 1 menit`).
- Memastikan data dikirim sekali per menit tanpa memblokir operasi lainnya.

---

## Panduan Indikator LED

| Warna LED | Status | Arti |
|-----------|--------|------|
| 🔴 Merah | ON (Solid) | Startup perangkat / Standby normal |
| 🔵 Biru | Berkedip | Sedang menghubungkan ke Wi-Fi |
| 🔵 Biru | ON (Solid) | Berhasil terhubung ke Wi-Fi |
| 🔵 Biru + 🔴 Merah | Keduanya Berkedip (4x) | Sensor DHT21 gagal membaca |
| 🟢 Hijau | Kilat singkat | Data berhasil terkirim ke server (`HTTP 2xx`) |
| 🔴 Merah | Berkedip (2x) | Pengiriman HTTP POST gagal atau Wi-Fi terputus |

---

## Transmisi Data

Data dikirim melalui **HTTP POST** ke endpoint server jarak jauh berikut:

### Endpoint

| Tipe Data | URL |
|-----------|-----|
| Suhu | `https://is4ac-nursery.research-ai.my.id/public/temperature_data.php` |
| Kelembaban | `https://is4ac-nursery.research-ai.my.id/public/humidity_data.php` |

### Format Body POST

```text
id_alat=1&nilai=27.50
```

| Field | Tipe | Keterangan |
|-------|------|------------|
| `id_alat` | Integer | Identifikasi perangkat (saat ini bernilai `1`) |
| `nilai` | Float (2 desimal) | Nilai pembacaan sensor |

---

## Struktur Project

```text
kopi-greenhouse-aircontrol-iot/
├── src/
│   └── main.cpp               # Kode sumber firmware utama
├── include/
│   ├── README                 # Info direktori include PlatformIO
│   └── secrets.example.h      # Template konfigurasi Wi-Fi, API key & endpoint
├── public/
│   ├── config.example.php     # Template konfigurasi DB & API key
│   ├── config.php             # Loader konfigurasi & koneksi DB
│   ├── ingest.php             # Helper bersama validasi POST & insert MySQL
│   ├── temperature_data.php   # Endpoint ingest suhu
│   ├── humidity_data.php      # Endpoint ingest kelembaban
│   └── amonia_data.php        # Endpoint ingest amonia (cadangan)
├── lib/
│   └── README                 # Info library privat PlatformIO
├── test/                      # Direktori pengujian PlatformIO
├── platformio.ini             # Konfigurasi project PlatformIO
├── .gitignore
└── README.md
```

---

## Dependensi & Library

| Library | Versi | Fungsi |
|---------|-------|--------|
| [Adafruit DHT Sensor Library](https://github.com/adafruit/DHT-sensor-library) | `^1.4.6` | Membaca suhu dan kelembaban DHT21 |
| `ESP8266WiFi` | Bawaan | Manajemen koneksi Wi-Fi |
| `ESP8266HTTPClient` | Bawaan | Permintaan HTTP POST ke server |
| `Adafruit_Sensor` | Dependensi DHT | Layer abstraksi sensor terpadu |

---

## Cara Memulai

### Prasyarat

- [PlatformIO IDE](https://platformio.org/) (ekstensi VS Code atau standalone)
- Board NodeMCU v2
- Sensor DHT21 terhubung ke `D7`
- Jaringan Wi-Fi aktif (2.4 GHz)
- Kabel USB (untuk flashing)

### Langkah-langkah

1. **Clone repository:**

   ```bash
   git clone https://github.com/agungkurniawanid/kopi-greenhouse-aircontrol-iot.git
   cd kopi-greenhouse-aircontrol-iot
   ```

2. **Buka di PlatformIO (VS Code):**
   - Buka folder project di VS Code.
   - PlatformIO akan otomatis mendeteksi `platformio.ini` dan menginstal dependensi.

3. **Sesuaikan konfigurasi Wi-Fi dan server (lihat [Konfigurasi](#konfigurasi)).**

4. **Build & Upload:**

   ```bash
   pio run --target upload
   ```

   Atau gunakan tombol toolbar PlatformIO (✓ Build → → Upload).

5. **Monitor output serial:**

   ```bash
   pio device monitor --baud 115200
   ```

---

## Konfigurasi

Sebelum upload firmware, salin `include/secrets.example.h` menjadi `include/secrets.h` (di-ignore Git) lalu sesuaikan nilainya:

```cpp
#define WIFI_SSID "NAMA_WIFI_ANDA"
#define WIFI_PASSWORD "PASSWORD_WIFI_ANDA"

#define DEVICE_ID 1
#define API_KEY "CHANGE_ME_API_KEY"

#define URL_TEMPERATURE "https://server-anda.com/public/temperature_data.php"
#define URL_HUMIDITY "https://server-anda.com/public/humidity_data.php"
```

Untuk backend PHP, salin `public/config.example.php` menjadi `public/config.local.php` (di-ignore Git) atau atur environment variable (`DB_HOST`, `DB_USER`, `DB_PASS`, `DB_NAME`, `DB_PORT`, `API_KEY`) dengan `API_KEY` yang sama.

> ⚠️ **Catatan:** `upload_port` di `platformio.ini` dikomentari agar PlatformIO mendeteksi port USB secara otomatis. Aktifkan secara manual jika diperlukan:
>
> ```ini
> ; upload_port = COM3   ; Ubah ke port COM Anda (misal: COM5, /dev/ttyUSB0)
> ```

---

## Output Serial Monitor

Output tipikal saat berjalan normal:

```text
Start Program
Connecting to : SSID13
....
Connected to WiFi network with IP Address: 192.168.1.xx

Run Loop Program
humidity :85.30
temperature :27.50
AllSensor OK
https://is4ac-nursery.research-ai.my.id/public/temperature_data.php
id_alat=1&nilai=27.50
{"status":"success","message":"Data saved"}
https://is4ac-nursery.research-ai.my.id/public/humidity_data.php
id_alat=1&nilai=85.30
{"status":"success","message":"Data saved"}
```

---

Dikembangkan oleh **Inovokasi 2024** · Bagian dari sistem riset **IQACS Kopi Nursery**

<!-- cspell:enable -->

