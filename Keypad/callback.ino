void onSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  Serial.print("Keypad: Sent to ");
  for (int i=0;i<6;i++){ Serial.printf("%02X",mac_addr[i]); if(i<5) Serial.print(":"); }
  Serial.print(" status ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "OK" : "Fail");
}

// receive callback
void onRecv(const uint8_t *mac, const uint8_t *data, int len) {
  if (len < (int)sizeof(msg_t)) return;
  memcpy(&incoming, data, sizeof(incoming));
  Serial.printf("Keypad: Received type=%d temp=%.1f hum=%.1f pos=%c dest=%c cmd=%c passRes=%d\n",
                incoming.type, incoming.temp, incoming.hum, incoming.pos, incoming.dest, incoming.cmd, incoming.passResult);

  if (incoming.type == MSG_TELEMETRY) {
    if (!passwordMode) {
      display.clearDisplay();
      display.setTextSize(2);
      display.setCursor(0,0);
      display.print("TEMP: ");
      display.println(String(incoming.temp,1));
      display.print("HUM: ");
      display.println(String(incoming.hum,1));
      display.print("Pos: ");
      display.println(incoming.pos);
      display.print("Dest: ");
      display.println(incoming.dest);
      display.display();
    }
  }
  else if (incoming.type == MSG_PASS_REQ) {
    // vehicle asks for password now
    passwordMode = true;
    passwordInput = "";
    display.clearDisplay();
    display.setTextSize(2);
    display.setCursor(0,0);
    display.println("Password:");
    display.display();
    Serial.println("Keypad: Enter password requested by vehicle");
  }
  else if (incoming.type == MSG_JOB_DONE) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(0,0);
    display.println("Pharmacy JOB DONE");
    display.display();
    Serial.println("Keypad: Pharmacy JOB DONE received");
  }
}