#include <WiFi.h>
#include <esp_now.h>
#include <DHT.h>
#include <ESP32Servo.h>

// ===== pins =====
#define TRIG_PIN 22
#define ECHO_PIN 21
#define DHT_PIN 5
#define DHT_TYPE DHT11
#define RELAY_COOLING 23
#define LEFT_IR_PIN 15
#define RIGHT_IR_PIN 15
#define DOOR1_PIN 18  // 0=open, 105=close
#define DOOR2_PIN 19  // 100=open, 10=close
#define speed 150
#define left_CH 14
#define right_CH 15
int IN1 = 13;
int IN2 = 12;
int IN3 = 27;
int IN4 = 14;
int ENA = 16;
int ENB = 17;
int sensor_pin[6] = { 36, 39, 34, 35, 32, 33 };

// ===== MAC addresses (user-supplied) =====
uint8_t MAC_KEYPAD[6] = { 0x88, 0x57, 0x21, 0xB2, 0x3D, 0x4C };
uint8_t MAC_PHARMACY[6] = { 0xEC, 0xE3, 0x34, 0x19, 0x8D, 0x90 };
uint8_t MAC_H1[6] = { 0xEC, 0xE3, 0x34, 0x19, 0x5D, 0x5C };
uint8_t MAC_H2[6] = { 0xEC, 0xE3, 0x34, 0x19, 0xAF, 0xF0 };

// ===== message type constants =====
const uint8_t MSG_TELEMETRY = 0;
const uint8_t MSG_CMD = 1;
const uint8_t MSG_POSITION = 2;
const uint8_t MSG_REQUEST = 3;
const uint8_t MSG_JOB_DONE = 4;
const uint8_t MSG_PASS_REQ = 5;
const uint8_t MSG_PASS_RESP = 6;

// ===== common message struct (fixed size) =====
typedef struct {
  uint8_t type;  // MSG_*
  float temp;
  float hum;
  char pos;  // 'D','F','H','h','N'
  char dest;
  char cmd;            // 'A'..'D' (for MSG_CMD)
  uint8_t passResult;  // 1 OKAY, 0 DENY (MSG_PASS_RESP)
  uint32_t param;      // generic param (e.g., dispense ms)
} msg_t;

// ===== globals =====
DHT dht(DHT_PIN, DHT_TYPE);
Servo servo1, servo2;

bool doorsOpen = 0, obstacleDetected = 0;
unsigned long lastTelemetryMillis = 0, sonarMillis = 0;
const unsigned long TELEMETRY_INTERVAL = 2000UL;

char currentPosition = 'D';  // initial position
char startTarget = 'N';
char finalTarget = 'N';
bool isPharmacyPickup = false;

bool requestSentToPharmacy = false;
bool jobDoneFlag = false;

bool passApproved = false;

unsigned long stateMillis = 0;
unsigned long doorOpenedAt = 0;

// door auto-close duration
const unsigned long DOOR_AUTO_CLOSE_MS = 10000;  // 10s

// non-blocking pharmacy timings
const unsigned long PHARM_OPEN_DELAY_MS = 1000UL;       // wait 1s then open doors
const unsigned long PHARM_AFTER_OPEN_WAIT_MS = 1000UL;  // wait 1s then request
const unsigned long PHARM_AFTER_JOB_WAIT_MS = 1000UL;   // wait 1s after JOB_DONE before closing & move

// ===== states =====
enum VehicleState {
  VS_IDLE,
  VS_MOVING_TO_START,
  VS_AT_START_OPEN_SEQUENCE,
  VS_WAITING_FOR_JOB,
  VS_CLOSE_AND_PREPARE_DROP,
  VS_MOVING_TO_DROP,
  VS_ARRIVED_AT_DROP_WAIT_PASS,
  VS_WAIT_FOR_IR_AND_OPEN,
  VS_DOORS_OPEN_ACTIVE
};
VehicleState vstate = VS_IDLE;



int s[6];
int mid_value = 2000;
int sensor, sum;
int base[6] = { 1, 2, 4, 8, 16, 32 };
char turn = 's';


void setup() {
  Serial.begin(115200);
  delay(50);
  Serial.println("Vehicle: setup starting...");

  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);
  servo1.setPeriodHertz(50);
  servo2.setPeriodHertz(50);
  servo1.attach(DOOR1_PIN);
  servo2.attach(DOOR2_PIN);
  closeBothDoors();

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  //board manager v3 updated code
  ledcAttach(ENA, 1000, 8);
  ledcAttach(ENB, 1000, 8);

  //this code was for board manager V2, now upgraded above
  // ledcSetup(left_CH, 1000, 8);
  // ledcSetup(right_CH, 1000, 8);
  // ledcAttachPin(ENA, left_CH);
  // ledcAttachPin(ENB, right_CH);

  dht.begin();
  pinMode(RELAY_COOLING, OUTPUT);
  digitalWrite(RELAY_COOLING, LOW);
  pinMode(LEFT_IR_PIN, INPUT);
  pinMode(RIGHT_IR_PIN, INPUT);

  WiFi.mode(WIFI_STA);
  Serial.print("Vehicle MAC: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("Vehicle: ESP-NOW init failed");
    return;
  }
  esp_now_register_send_cb(onDataSent);
  esp_now_register_recv_cb(onDataRecv);

  addPeer(MAC_KEYPAD);
  addPeer(MAC_PHARMACY);
  addPeer(MAC_H1);
  addPeer(MAC_H2);

  Serial.println("Vehicle: setup complete, state=IDLE");
  vstate = VS_IDLE;
}

// ===== main loop =====
void loop() {
  unsigned long now = millis();

  // telemetry: send unless we are blocking for password request (pause while waiting for password response or waiting to open for IR)
  bool pauseTelemetry = (vstate == VS_ARRIVED_AT_DROP_WAIT_PASS || vstate == VS_WAIT_FOR_IR_AND_OPEN);
  if (!pauseTelemetry && now - lastTelemetryMillis >= TELEMETRY_INTERVAL) {
    lastTelemetryMillis = now;
    sendTelemetry();
  }

  // state machine (non-blocking)
  switch (vstate) {
    case VS_IDLE:
      // nothing, waiting for CMD
      break;

    case VS_MOVING_TO_START:
      // drive using line_follow()
      line_follow();
      // arrival will be triggered when nodes send POSITION messages
      break;

    case VS_AT_START_OPEN_SEQUENCE:
      // non-blocking sequence:
      // at state entry we recorded stateMillis
      motor(0, 0);
      if (now - stateMillis >= PHARM_OPEN_DELAY_MS && !doorsOpen) {
        openBothDoors();
      }

      if (!requestSentToPharmacy && now - stateMillis >= (PHARM_OPEN_DELAY_MS + PHARM_AFTER_OPEN_WAIT_MS)) {
        // send request to pharmacy
        if (isPharmacyPickup) {
          sendRequestToPharmacy();
          // requestSentToPharmacy = true;
          // move to WAITING_FOR_JOB
          vstate = VS_WAITING_FOR_JOB;
          Serial.println("Vehicle: REQUEST sent -> now waiting for pharmacy JOB_DONE");
        }

        else {
          if (digitalRead(LEFT_IR_PIN) == LOW) {
            jobDoneFlag = true;
            vstate = VS_WAITING_FOR_JOB;
            Serial.println("Vehicle: REQUEST sent -> Loading Organ");
          }
        }

        stateMillis = millis();  // mark time when entered WAITING_FOR_JOB
      }
      break;

    case VS_WAITING_FOR_JOB:
      // Wait for jobDoneFlag to be set by onDataRecv
      if (jobDoneFlag) {
        // once job done, wait PHARM_AFTER_JOB_WAIT_MS then close doors and start moving to drop
        if (now - stateMillis >= PHARM_AFTER_JOB_WAIT_MS) {
          closeBothDoors();
          // prepare for moving to drop
          vstate = VS_MOVING_TO_DROP;
          jobDoneFlag = false;
          requestSentToPharmacy = false;

          // ensure relay keeps cooling until arrival at hospital (user spec)
          digitalWrite(RELAY_COOLING, HIGH);
          Serial.println("Vehicle: Pharmacy job done -> closing doors and moving to drop");
        }
      }
      break;

    case VS_MOVING_TO_DROP:
      // drive using line_follow()
      line_follow();
      // arrival will be detected by incoming POSITION messages
      break;

    case VS_ARRIVED_AT_DROP_WAIT_PASS:
      // we already sent PASS_REQ when we detected arrival
      // wait for pass response (onDataRecv sets passApproved and moves to next)
      // no active task
      motor(0, 0);
      break;

    case VS_WAIT_FOR_IR_AND_OPEN:
      // after passApproved true, wait for LEFT_IR trigger to open doors
      if (passApproved) {
        if (digitalRead(LEFT_IR_PIN) == LOW && !doorsOpen) {
          Serial.println("Vehicle: LEFT_IR triggered and pass OK -> opening doors");
          openBothDoors();
          vstate = VS_DOORS_OPEN_ACTIVE;
          doorOpenedAt = now;
          doorsOpen = 1;
          digitalWrite(RELAY_COOLING, LOW);
        }
      }
      break;

    case VS_DOORS_OPEN_ACTIVE:
      if (!digitalRead(RIGHT_IR_PIN)) doorOpenedAt = now;
      // auto-close after timeout
      if (doorsOpen && (now - doorOpenedAt >= 10000)) {
        closeBothDoors();
        // after closing doors at hospital: turn off cooling, set destination to N and go IDLE
        finalTarget = 'N';
        startTarget = 'N';
        currentPosition = finalTarget;
        passApproved = false;
        doorsOpen = 0;
        vstate = VS_IDLE;
        Serial.println("Vehicle: Completed drop -> cooling off, idle");
      }
      break;
  }

  // small yield
  delay(1);
}
