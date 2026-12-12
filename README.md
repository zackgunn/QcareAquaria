# QCare Aquaria – GitHub Pages + ThingSpeak

## Kandungan
- `index.html`: dashboard statik, paparan pH/kekeruhan, graf ThingSpeak dan slot kamera.
- `config.js`: tetapan Channel ID, Read API Key, nombor field dan URL stream kamera.

## Setup GitHub Pages
1. Cipta repository GitHub bernama `USERNAME.github.io` (atau repository biasa).
2. Upload kedua-dua `index.html` dan `config.js` ke root repository.
3. Buka **Settings → Pages**.
4. Di **Build and deployment**, pilih **Deploy from a branch**, branch `main`, folder `/ (root)`, kemudian Save.
5. Alamat laman akan menjadi `https://USERNAME.github.io/` untuk repository khas, atau `https://USERNAME.github.io/REPOSITORY/` untuk repository biasa.

## Setup ThingSpeak
1. Buka ThingSpeak dan cipta Channel.
2. Namakan Field 1 sebagai `pH` dan Field 2 sebagai `Turbidity`.
3. Salin Channel ID ke `THINGSPEAK_CHANNEL_ID` dalam `config.js`.
4. Jika channel private, masukkan **Read API Key** ke `THINGSPEAK_READ_API_KEY`. Untuk channel public, biarkan kosong.
5. Dalam firmware ESP32, hantar bacaan ke ThingSpeak:
   - `field1` = nilai `phValue`
   - `field2` = nilai `turbidityPercent`
6. Dashboard mengambil bacaan terakhir setiap 20 saat dan memaparkan graf untuk Field 1 dan Field 2.

Contoh URL update (untuk digunakan oleh firmware sahaja):
`https://api.thingspeak.com/update?api_key=YOUR_WRITE_API_KEY&field1=PH_VALUE&field2=TURBIDITY_VALUE`

**Penting:** Jangan letakkan Write API Key dalam `config.js` atau JavaScript frontend. Fail GitHub Pages adalah awam.

## Kamera ESP32-CAM
HTML asal menggunakan `http://192.168.100.122:81/stream`. Itu alamat LAN dan stream HTTP. GitHub Pages menggunakan HTTPS, jadi browser biasanya menyekat kandungan HTTP (mixed content), dan alamat LAN tidak boleh dicapai dari luar rangkaian rumah/kampus.

Untuk paparan dari internet, sediakan URL HTTPS yang boleh dicapai secara awam melalui reverse proxy/tunnel yang selamat atau platform streaming yang menyokong HTTPS, kemudian masukkan URL itu ke `CAMERA_STREAM_URL`. Uji URL stream secara terus dahulu. Jangan expose panel kawalan kamera atau ESP32 tanpa authentication.

## Kawalan pam dan feeder
Firmware asal mendedahkan `POST /api/feed` dan `POST /api/pump?mode=...` pada ESP32 dan melindunginya menggunakan HTTP Basic Authentication. Endpoint ini hanya tersedia pada alamat ESP32, bukan secara automatik melalui GitHub Pages.

Browser dari GitHub Pages juga tidak boleh terus memanggil alamat HTTP lokal dengan selamat (HTTPS mixed-content/CORS). Butang kawalan dalam dashboard ini sengaja dinyahaktifkan sehingga ada endpoint HTTPS yang selamat atau mekanisme arahan awan.

Cadangan kawalan jauh: ESP32 membaca arahan daripada channel ThingSpeak (contohnya field arahan) dan melaksanakan arahan dengan validasi/timeout. Ini memerlukan perubahan firmware dan reka bentuk keselamatan tambahan. Jangan simpan Write API Key dalam frontend.

## Nota keselamatan penting
Fail firmware asal mengandungi SSID/password Wi-Fi dan login web dalam teks biasa. Jangan commit fail `.ino` asal ke repository awam. Tukar password Wi-Fi dan password web yang telah dikongsi, kemudian simpan rahsia dalam fail tempatan yang tidak dimuat naik ke GitHub.
