// Tetapan awam sahaja. Jangan masukkan ThingSpeak WRITE API KEY atau kata laluan di sini.
window.QCARE_CONFIG = {
  THINGSPEAK_CHANNEL_ID: "3618330",
  THINGSPEAK_READ_API_KEY: "Y1I61A7QRQ4MGAHJ",
  TALKBACK_ID: "58805",
  TALKBACK_API_KEY: "314LKLE01MJYBEOV",

  // Pemetaan field (mesti sama dengan firmware ESP32-S3)
  PH_FIELD: 1,
  TURBIDITY_FIELD: 2,
  FEEDER_FIELD: 3,
  PUMP_FIELD: 4,

  CAMERA_STREAM_URL: "https://cam-relay-2lln.onrender.com/stream",
  CAMERA_AUTOSTART: false,   // false = siaran tidak bermula sendiri
};
