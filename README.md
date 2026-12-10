# ETHERARM-ROBO
Source Code Proyek ETHERARM ROBO
# ETHERARM ROBO
### Sistem Lengan Robot Mini Berbasis ESP32 dengan Kendali Manual melalui Antarmuka Web Terintegrasi

## Deskripsi Proyek
ETHERARM ROBO merupakan proyek pengembangan lengan robot mini berbasis ESP32 yang dikendalikan melalui antarmuka web. Sistem menggunakan empat motor servo untuk menggerakkan bagian basis, bahu, siku, dan gripper.

## Struktur File
- `EtherArm-Robo.ino` – Program utama ESP32.
- `gambar.h` – File aset gambar untuk antarmuka website.

## Library yang Digunakan
- ESP32Servo
- ESPAsyncWebServer
- AsyncTCP

## Cara Menggunakan
1. Buka file `EtherArm-Robo.ino` menggunakan Arduino IDE.
2. Pastikan file `gambar.h` berada dalam folder yang sama.
3. Pastikan board ESP32 dan library yang dibutuhkan telah tersedia.
4. Sesuaikan konfigurasi Wi-Fi dan servo jika diperlukan.
5. Upload program ke board ESP32.
6. Hubungkan perangkat ke jaringan Wi-Fi ESP32 untuk mengakses antarmuka kendali lengan robot.
