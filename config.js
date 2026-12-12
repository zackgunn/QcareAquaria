// Tetapan awam sahaja. Jangan masukkan ThingSpeak WRITE API KEY atau kata laluan di sini.
window.QCARE_CONFIG = {
  THINGSPEAK_CHANNEL_ID: "3618330",
  THINGSPEAK_READ_API_KEY: "Y1I61A7QRQ4MGAHJ",

  // Pemetaan field (mesti sama dengan firmware ESP32-S3)
  PH_FIELD: 1,
  TURBIDITY_FIELD: 2,
  PH_VOLT_FIELD: 3,   // baharu: voltan sensor pH
  PUMP_FIELD: 4,      // baharu: 1 = pam aktif, 0 = rehat
  MODE_FIELD: 5,      // baharu: 0 = auto, 1 = buka, 2 = tutup

  CAMERA_STREAM_URL: "https://cam-relay-2lln.onrender.com/stream",
  CAMERA_AUTOSTART: true,   // false = siaran tidak bermula sendiri

  DEVICE_API_URL: ""        // kosong = butang kawalan hanya paparan
};
