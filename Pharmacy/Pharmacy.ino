/* Pharmacy.ino
   - MAC: EC:E3:34:19:8D:90
   - Sonar trig=32 echo=33
   - Dispense relay on pin 27 (relayDuration ms - modifiable)
   - Sends POSITION 'F' only once every 10s when it detects the vehicle
   - When receives MSG_REQUEST from vehicle, dispenses (non-blocking) and sends MSG_JOB_DONE after completion (with 1s wait)
*/

#include <WiFi.h>
#include <esp_now.h>

#define TRIG_PIN 32
#define ECHO_PIN 33
#define RELAY_PIN 27

uint8_t MAC_VEHICLE[6] = { 0x88, 0x57, 0x21, 0xB2, 0x5A, 0x08 };

#define MSG_TELEMETRY 0
#define MSG_CMD 1
#define MSG_POSITION 2
#define MSG_REQUEST 3
#define MSG_JOB_DONE 4
#define MSG_PASS_REQ 5
#define MSG_PASS_RESP 6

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

msg_t m;

unsigned long lastCheck = 0;
const unsigned long CHECK_INTERVAL = 100UL;  // 100ms sonar check
unsigned long lastPositionSent = 0;
const unsigned long POSITION_SEND_INTERVAL = 300UL;  // 10s
int detectDistance = 20;                             // cm, adjustable

// dispensing state
bool dispensing = false, obsDetected = 0;
unsigned long dispenseStart = 0;
unsigned long relayDuration = 3000UL;  // ms: modifiable by changing this constant
bool jobPendingSend = false;
unsigned long jobDoneMark = 0;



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
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);

  WiFi.mode(WIFI_STA);
  Serial.print("Pharmacy MAC: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESPNow init fail");
    return;
  }
  esp_now_register_send_cb(onSent);
  esp_now_register_recv_cb(onRecv);

  esp_now_peer_info_t peer;
  memset(&peer, 0, sizeof(peer));
  memcpy(peer.peer_addr, MAC_VEHICLE, 6);
  peer.channel = 0;
  peer.encrypt = false;
  esp_now_add_peer(&peer);
}

void loop() {
  unsigned long now = millis();

  // sonar check
  if (now - lastCheck >= CHECK_INTERVAL) {
    lastCheck = now;
    long dist = readUltrasonic(TRIG_PIN, ECHO_PIN);
    Serial.println(dist);
    if (dist > 0 && dist <= detectDistance) {
      if (!obsDetected && now - lastPositionSent > POSITION_SEND_INTERVAL) {
        obsDetected = 1;
        // delay(POSITION_SEND_INTERVAL);
        memset(&m, 0, sizeof(m));
        m.type = MSG_POSITION;
        m.pos = 'F';
        esp_now_send(MAC_VEHICLE, (uint8_t*)&m, sizeof(m));
        Serial.printf("Pharmacy: Detected vehicle (dist=%ld) -> sent POSITION F\n", dist);
      }
    } 
    
    else {
      obsDetected = 0;
      lastPositionSent = now;
    }
  }

  // dispensing state handling (non-blocking)
  if (dispensing) {
    if (millis() - dispenseStart >= relayDuration) {
      // stop relay
      digitalWrite(RELAY_PIN, LOW);
      dispensing = false;
      jobPendingSend = true;
      jobDoneMark = millis();
      Serial.println("Pharmacy: Dispense complete; will send JOB_DONE after 1s");
    }
  }

  // send JOB_DONE after waiting 1s from dispensing end
  if (millis() - jobDoneMark >= 1000 && jobPendingSend) {
    memset(&m, 0, sizeof(m));
    m.type = MSG_JOB_DONE;
    esp_now_send(MAC_VEHICLE, (uint8_t*)&m, sizeof(m));
    jobPendingSend = false;
    Serial.println("Pharmacy: Sent JOB_DONE to vehicle");
  }

  delay(10);
}
