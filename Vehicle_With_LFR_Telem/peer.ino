// ===== setup =====
bool addPeer(uint8_t *mac) {
  esp_now_peer_info_t peer;
  memset(&peer, 0, sizeof(peer));
  memcpy(peer.peer_addr, mac, 6);
  peer.channel = 0;
  peer.encrypt = false;
  esp_err_t r = esp_now_add_peer(&peer);
  if (r != ESP_OK) {
    Serial.printf("Vehicle: esp_now_add_peer failed: %d\n", (int)r);
    return false;
  }
  return true;
}