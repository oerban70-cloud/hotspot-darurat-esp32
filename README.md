# Hotspot Darurat ESP32 — Jaringan WiFi Lokal Tanpa Router

WiFi rumah mati, HP keluarga langsung tidak bisa saling terhubung? ESP32
ini memancarkan jaringan WiFi sendiri (mode SoftAP). HP yang tersambung
membuka halaman lokal di **192.168.4.1**: papan pesan keluarga + status
jaringan.

Video Short: https://youtube.com/shorts/jGYnJNBr2Gg

Video tutorial lengkap: https://www.youtube.com/watch?v=oe3oHG_YVDw

> **Penting dan jujur:** ini jaringan **lokal** saja, **bukan pengganti
> internet**. Tanpa modem/router atau data seluler, hotspot ini tidak bisa
> membuka internet. Gunanya: kirim pesan antar-HP di rumah yang sama,
> halaman info darurat, dan fondasi kontrol alat lokal saat router mati.

## Cara kerja

1. ESP32 menjalankan SoftAP dengan SSID `Sagalana-Darurat`, kanal 6,
   maksimal 4 HP tersambung bersamaan.
2. Sambungkan HP ke WiFi itu (password bawaan `darurat123` — **ganti
   dulu sebelum dipakai**), lalu buka `http://192.168.4.1`.
3. Halaman lokal menampilkan jumlah HP tersambung, lama hotspot nyala,
   dan papan pesan. Pesan yang dikirim tersimpan di RAM (maksimal 8,
   hilang saat alat dimatikan).
4. LED indikator berkedip saat menunggu HP, menyala tetap begitu ada HP
   tersambung. Tombol menekan untuk menyalakan/mematikan hotspot.
5. DNS captive portal mengarahkan alamat lain ke halaman utama, jadi
   halaman biasanya muncul sendiri setelah tersambung.

## Wiring

| Komponen | Kaki | Sambung ke | Keterangan |
|---|---|---|---|
| LED merah | Anoda (A) | Resistor 220 ohm ke GPIO26 | Arus sekitar 5,9 mA |
| LED merah | Katoda (K) | GND | |
| Resistor 220 ohm | Kaki 1 | GPIO26 | |
| Resistor 220 ohm | Kaki 2 | Anoda LED | |
| Tombol tekan | Kaki 1 | GPIO27 | Pull-up internal ESP32 |
| Tombol tekan | Kaki 2 | GND | Tekan = nyala/mati AP |
| Power bank / adaptor | USB 5 V | VIN + GND ESP32 | Atau colok USB langsung |

Skema lengkap: `schematic.png`.

## Konfigurasi

Semua pengaturan ada di bagian atas sketch
`HotspotDaruratESP32/HotspotDaruratESP32.ino`:

- `AP_SSID` — nama WiFi yang muncul di HP.
- `AP_PASSWORD` — minimal 8 karakter (password 1–7 karakter membuat
  `WiFi.softAP()` gagal dan jaringan tidak muncul).
- `AP_CHANNEL` — kanal 1, 6, atau 11 yang tidak tumpang tindih di
  2,4 GHz; bawaan 6.
- `AP_MAX_CLIENTS` — bawaan core ESP32 adalah 4.
- `PIN_LED` (GPIO26) dan `PIN_BUTTON` (GPIO27).

## Angka terverifikasi

- Alamat SoftAP bawaan 192.168.4.1; klien mendapat alamat 192.168.4.x
  lewat DHCP.
- LED merah tegangan maju sekitar 2,0 V; arus lewat resistor 220 ohm
  dari GPIO 3,3 V: (3,3 − 2,0) / 220 = 5,9 mA, di bawah batas pin GPIO
  ESP32 sekitar 12 mA.
- Tombol memakai pull-up internal sekitar 45 kohm; arus saat ditekan
  sekitar 73 mikroampere.
- Compile terverifikasi (arduino-cli 1.6.0, ESP32 core 4.0.0, board
  ESP32 Dev Module): sketch 1.003.105 byte (76% flash), RAM global
  50.640 byte (15%). Library hanya bawaan core: WiFi, WebServer,
  DNSServer — tidak perlu install library tambahan.

## Catatan

- Sebagian HP menampilkan peringatan "tidak ada internet" dan bisa
  memutus sambungan otomatis; pilih "tetap tersambung" bila ditanya.
- Jangkauan dan kecepatan SoftAP ESP32 jauh di bawah router sungguhan;
  ini alat darurat lokal, bukan pengganti router.
- Ganti password bawaan sebelum dipakai, siapa pun dalam jangkauan bisa
  mencoba masuk ke jaringan lokalmu.
