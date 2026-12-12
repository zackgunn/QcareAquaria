// Tetapan awam sahaja. Jangan masukkan ThingSpeak WRITE API KEY atau kata laluan di sini.
window.QCARE_CONFIG = {
  // ---- ThingSpeak (data + graf) ----
  THINGSPEAK_CHANNEL_ID: "3618330",
  THINGSPEAK_READ_API_KEY: "Y1I61A7QRQ4MGAHJ",

  // Pemetaan field (mesti sama dengan firmware)
  PH_FIELD: 1,
  TURBIDITY_FIELD: 2,
  FEEDER_FIELD: 3,
  PUMP_STATUS_FIELD: 4,   // dahulu PUMP_FIELD

  // ---- MQTT (kawalan masa nyata: makan ikan & pam) ----
  MQTT_URL: "wss://broker.hivemq.com:8884/mqtt",
  MQTT_CMD_TOPIC: "qcare-47b17f17ddfb/cmd",
  MQTT_STATE_TOPIC: "qcare-47b17f17ddfb/state",

  // ---- Kamera ----
  CAMERA_STREAM_URL: "https://cam-relay-2lln.onrender.com/stream",
  CAMERA_AUTOSTART: false
};
