# Tugas Week 3 IoT — Room Climate Monitor (ESP32 + Firebase + Blynk)

## Deskripsi Singkat
Proyek ini merupakan sistem pemantauan suhu dan kelembapan ruangan berbasis **ESP32** yang disimulasikan menggunakan **Wokwi (PlatformIO VS Code)** dengan arsitektur *Dual-Cloud*:
- **LCD 16x2 I2C** sebagai tampilan monitor lokal beserta status kondisi ruangan (`Dingin` < 20°C, `Nyaman` 20–30°C, `Panas` > 30°C).
- **Blynk IoT** sebagai *dashboard* pemantauan *real-time* (pembaruan setiap 3 detik melalui Virtual Pin `V0` dan `V1`).
- **Firebase Realtime Database** sebagai pencatat riwayat data (*data logger*) dalam format JSON beserta *timestamp* ke path `/room_climate_monitor` setiap 15 detik.

> **Catatan Keamanan:** Seluruh kredensial sensitif (`BLYNK_AUTH_TOKEN`, `USER_EMAIL`, `USER_PASSWORD`, `API_KEY`, dan `DATABASE_URL`) di dalam `src/main.cpp` telah diganti dengan *placeholder*.

---

## Komponen & Pemetaan Pin

| Komponen | Pin Komponen | Pin ESP32 | Keterangan |
| :--- | :--- | :--- | :--- |
| **Sensor DHT22** | VCC | `5V` | Catu daya (simulasi Wokwi) |
| | GND | `GND` | Ground |
| | SDA (Data) | `GPIO 12` | Pembacaan suhu (°C) & kelembapan (%) |
| **LCD 16x2 I2C (`0x27`)** | VCC | `5V` | Catu daya LCD |
| | GND | `GND` | Ground |
| | SDA | `GPIO 21` | Jalur data I2C |
| | SCL | `GPIO 22` | Jalur clock I2C |

---

## Link Simulasi Wokwi
- Simulasi dijalankan menggunakan **Wokwi Simulator for VS Code** dengan konfigurasi rangkaian pada [`diagram.json`](./diagram.json) dan [`wokwi.toml`](./wokwi.toml).
- *(Opsional — hapus baris ini jika tidak membuat versi web)* Link Wokwi Web: [Buka Simulasi Wokwi](https://wokwi.com/projects/482074786283010049)

---

## Dokumentasi Rangkaian
![Rangkaian ESP32 DHT22 LCD I2C di Wokwi](assests/rangakaian-wokwi.png)

---

## Bukti Pengujian (Dua Kondisi Sensor)

Pengujian dilakukan dengan mengubah nilai suhu pada sensor **DHT22** di Wokwi pada dua kondisi berbeda, menunggu minimal satu siklus pengiriman penuh (15 detik), lalu mencocokkan nilai field `sensor_value/temperature` pada *record* terbaru di **Firebase Realtime Database** dengan nilai Virtual Pin `V0` pada dashboard **Blynk**.

| Kondisi | Suhu di Wokwi | Suhu Diharapkan di Firebase (`sensor_value/temperature`) | Suhu Aktual di Firebase | Suhu Diharapkan di Blynk (`V0`) | Suhu Aktual di Blynk | Status LCD |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **1** | 25.6°C | 25.6°C | 25.6°C | 25.6°C | 25.6°C | `Nyaman` |
| **2** | 35°C | 35°C | 35.0°C | 35°C | 35°C | `Panas` |

### Kondisi 1: Suhu 25°C (Ruangan Nyaman)
Pada kondisi ini, *slider* DHT22 diatur ke **25°C**. Setelah satu siklus pengiriman, data tersimpan pada *node* `/room_climate_monitor` dengan `sensor_value/temperature: 25` dan nilai `V0` di dashboard Blynk ikut menampilkan **25°C**.

- **Firebase Realtime Database (25°C):**
  ![Firebase Kondisi 25C](assests/firebase-25.6c.png)
- **Dashboard Blynk (25°C):**
  ![Blynk Kondisi 25C](assests/blynnk-25c.png)

### Kondisi 2: Suhu 35°C (Ruangan Panas)
Pada kondisi ini, *slider* DHT22 dinaikkan ke **35°C**. Layar LCD berubah menampilkan status `Panas`, *record* terbaru di Firebase mencatat `sensor_value/temperature: 35`, dan *gauge* `V0` di dashboard Blynk langsung menyesuaikan ke **35°C**.

- **Firebase Realtime Database (35°C):**
  ![Firebase Kondisi 35C](assests/firbase-35.c.png)
- **Dashboard Blynk (35°C):**
  ![Blynk Kondisi 35C](assests/blynk-35c.png)