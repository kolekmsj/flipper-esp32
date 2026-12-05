# FlipperESP32 Firmware BIN Builder (Siap Flash ke ESP32)

Paket ZIP ini berisi kode firmware ESP32 dan konfigurasi **GitHub Actions** untuk menghasilkan file `.bin` siap *flash* secara otomatis (tanpa perlu instal Arduino IDE di PC).

## Cara Mendapatkan File `.bin` Siap Instal
1. Buat repository baru di GitHub.
2. Ekstrak file ZIP ini dan upload seluruh isinya (`.github` dan `FlipperESP32`) ke repository tersebut.
3. Buka tab **Actions** di GitHub, pilih **Build ESP32 Firmware BIN**, dan tunggu hingga selesai (centang hijau).
4. Unduh artifact **`FlipperESP32-BIN-ReadyToFlash`** yang berisi:
   - `FlipperESP32.ino.bootloader.bin` (offset `0x1000`)
   - `FlipperESP32.ino.partitions.bin` (offset `0x8000`)
   - `FlipperESP32.ino.bin` (offset `0x10000`)
   - `FlipperESP32.ino.merged.bin` (offset `0x0` — file tunggal siap langsung di-flash!)

## Cara Instal `.bin` ke ESP32 dari HP / Browser
1. Hubungkan ESP32 ke HP menggunakan kabel **USB OTG** (atau ke PC).
2. Buka situs web flasher resmi Espressif (**ESP Launchpad / Adafruit WebSerial ESPTool**) di Chrome.
3. Pilih file **`FlipperESP32.ino.merged.bin`** dengan alamat offset **`0x0`**, lalu klik **Program / Flash**.
4. Setelah selesai, sambungkan Wi-Fi HP ke **`FlipperESP32-Control`** (sandi: `12345678`) dan buka **`http://192.168.4.1`**.
