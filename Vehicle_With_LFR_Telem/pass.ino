void sendPassRequestToKeypad(char atPos) {
  msg_t m;
  memset(&m, 0, sizeof(m));
  m.type = MSG_PASS_REQ;
  m.pos = atPos;
  esp_err_t r = esp_now_send(MAC_KEYPAD, (uint8_t *)&m, sizeof(m));
  Serial.printf("Vehicle: Sent PASS_REQ for pos=%c res=%d\n", atPos, (int)r);
}