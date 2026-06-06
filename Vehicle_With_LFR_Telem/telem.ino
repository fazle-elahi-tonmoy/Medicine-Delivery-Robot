// send telemetry struct to keypad
void sendTelemetry() {
  msg_t m;
  memset(&m, 0, sizeof(m));
  m.type = MSG_TELEMETRY;
  m.temp = dht.readTemperature();
  m.hum = dht.readHumidity();
  m.pos = currentPosition;
  m.dest = finalTarget == 'N' ? 'N' : finalTarget;
  esp_err_t res = esp_now_send(MAC_KEYPAD, (uint8_t *)&m, sizeof(m));
  // Serial.printf("Vehicle: Sent TELEMETRY T=%.1f H=%.1f Pos=%c Dest=%c res=%d\n",
  //               m.temp, m.hum, m.pos, m.dest, (int)res);
}
