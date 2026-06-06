void sendRequestToPharmacy() {
  // preferred: struct with MSG_REQUEST
  msg_t m;
  memset(&m, 0, sizeof(m));
  m.type = MSG_REQUEST;
  m.pos = 'F';
  m.dest = finalTarget;
  esp_err_t r = esp_now_send(MAC_PHARMACY, (uint8_t *)&m, sizeof(m));
  Serial.printf("Vehicle: Sent MSG_REQUEST to pharmacy (finalTarget=%c) res=%d\n", finalTarget, (int)r);
}