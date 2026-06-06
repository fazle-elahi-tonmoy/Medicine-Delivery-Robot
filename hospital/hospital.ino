/* Hospital.ino
   - Sonar trig=25 echo=26
   - If detects vehicle, send POSITION myPos once every 10s (millis-based)
*/

#include <WiFi.h>
#include <esp_now.h>

#define TRIG_PIN 25
#define ECHO_PIN 26

// set this to 'H' (hospital1) or 'h' (hospital2) before uploading
char MY_POS = 'h';

uint8_t MAC_VEHICLE[6] = { 0x88, 0x57, 0x21, 0xB2, 0x5A, 0x08 };

#define MSG_POSITION 2

typedef struct {
  uint8_t type;
  float temp;
  float hum;
  char pos;
  char dest;
  char cmd;
  uint8_t passResult;
  uint32_t param;
} msg_t;

unsigned long lastCheck = 0;
const unsigned long CHECK_INTERVAL = 100UL;
unsigned long lastPositionSent = 0;
const unsigned long POSITION_SEND_INTERVAL = 1000UL;  // 10s
int detectDistance = 20;                              // cm

void onSent(const uint8_t *mac, esp_now_send_status_t status) {
  // optional debug
}

long readUltrasonic(int trig, int echo) {
  digitalWrite(trig, LOW);
  delayMicroseconds(2);
  digitalWrite(trig, HIGH);
  delayMicroseconds(10);
  digitalWrite(trig, LOW);
  long d = pulseIn(echo, HIGH, 5000);
  if (d == 0) return -1;
  return (long)(d * 0.034 / 2.0);
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  WiFi.mode(WIFI_STA);
  Serial.print("Hospital MAC: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed");
    return;
  }
  esp_now_register_send_cb(onSent);

  esp_now_peer_info_t peer;
  memset(&peer, 0, sizeof(peer));
  memcpy(peer.peer_addr, MAC_VEHICLE, 6);
  peer.channel = 0;
  peer.encrypt = false;
  esp_now_add_peer(&peer);
}

void loop() {
  unsigned long now = millis();
  if (now - lastCheck >= CHECK_INTERVAL) {
    lastCheck = now;
    long dist = readUltrasonic(TRIG_PIN, ECHO_PIN);
    Serial.println(dist);
    if (dist > 0 && dist <= detectDistance) {
      if (now - lastPositionSent >= POSITION_SEND_INTERVAL) {
        msg_t m;
        memset(&m, 0, sizeof(m));
        m.type = MSG_POSITION;
        m.pos = MY_POS;
        esp_now_send(MAC_VEHICLE, (uint8_t *)&m, sizeof(m));
        lastPositionSent = now;
        Serial.printf("Hospital: Detected vehicle dist=%ld -> sent POSITION %c\n", dist, MY_POS);
      }
    }
  }
  delay(1);
}
