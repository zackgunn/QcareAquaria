// Tetapan awam sahaja. Jangan masukkan ThingSpeak WRITE API KEY atau kata laluan di sini.
window.QCARE_CONFIG = {
  // ThingSpeak > Channels > My Channel > Channel ID
  THINGSPEAK_CHANNEL_ID: "3618330",
  // Read API Key sahaja jika channel private. Biarkan "" jika channel public.
  THINGSPEAK_READ_API_KEY: "Y1I61A7QRQ4MGAHJ",
  // Pemetaan default yang dicadangkan: Field 1 = pH, Field 2 = Turbidity (%)
  PH_FIELD: 1,
  TURBIDITY_FIELD: 2,

  // URL stream kamera HTTPS yang boleh dicapai dari internet.
  // ESP32-CAM anda sebelum ini menggunakan http://192.168.100.122:81/stream,
  // tetapi alamat IP lokal/HTTP itu tidak akan berfungsi dari GitHub Pages HTTPS.
  CAMERA_STREAM_URL: "https://cam-relay-2lln.onrender.com/stream"
};
