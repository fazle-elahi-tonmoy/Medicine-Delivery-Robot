void onSent(const esp_now_send_info_t *info, esp_now_send_status_t status) {
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Pharmacy: Sent OK" : "Pharmacy: Sent FAIL");
}

void onRecv(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  if (len < (int)sizeof(msg_t)) return;
  msg_t m;
  memcpy(&m, data, sizeof(m));
  Serial.printf("Pharmacy: Received type=%d cmd=%c\n", m.type, m.cmd);
  if (m.type == MSG_REQUEST) {
    // start dispensing (non-blocking)
    if (!dispensing) {
      dispensing = true;
      dispenseStart = millis();
      digitalWrite(RELAY_PIN, HIGH);
      Serial.printf("Pharmacy: Start dispensing for %lu ms\n", relayDuration);
    }
  }
}