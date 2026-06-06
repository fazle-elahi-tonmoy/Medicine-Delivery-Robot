#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Keypad.h>
#include <esp_now.h>
#include <WiFi.h>

// OLED
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// Keypad
const byte ROWS = 4, COLS = 4;
char keys[ROWS][COLS] = {
  { '1','2','3','A' },
  { '4','5','6','B' },
  { '7','8','9','C' },
  { '#','0','*','D' }
};
byte rowPins[ROWS] = {26,25,33,32};
byte colPins[COLS] = {13,12,14,27};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// Vehicle MAC
uint8_t MAC_VEHICLE[6] = {0x88,0x57,0x21,0xB2,0x5A,0x08};

// message types match vehicle
#define MSG_TELEMETRY   0
#define MSG_CMD         1
#define MSG_POSITION    2
#define MSG_REQUEST     3
#define MSG_JOB_DONE    4
#define MSG_PASS_REQ    5
#define MSG_PASS_RESP   6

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

msg_t incoming;
msg_t outgoing;

// UI / password
bool passwordMode = false;
String passwordInput = "";
const String CORRECT_PASSWORD = "135116";
unsigned long clearedShownAt = 0;
const unsigned long CLEARED_SHOW_MS = 1000UL;

// telemetry buffer
String lastTelemetry = "";


// helper to send MSG_CMD
void sendCMD(char c) {
  msg_t m; memset(&m,0,sizeof(m));
  m.type = MSG_CMD;
  m.cmd = c;
  esp_err_t r = esp_now_send(MAC_VEHICLE, (uint8_t*)&m, sizeof(m));
  Serial.printf("Keypad: Sent CMD %c result=%d\n", c, (int)r);
}

// helper send PASS_RESP
void sendPassResp(uint8_t result) {
  msg_t m; memset(&m,0,sizeof(m));
  m.type = MSG_PASS_RESP;
  m.passResult = result;
  esp_err_t r = esp_now_send(MAC_VEHICLE, (uint8_t*)&m, sizeof(m));
  Serial.printf("Keypad: Sent PASS_RESP %d result=%d\n", result, (int)r);
}

// UI helpers
void showPasswordScreen(String pass) {
  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(0,0);
  display.println("Password:");
  display.setCursor(0,28);
  display.print(pass);
  // for (unsigned i=0;i<passwordInput.length();++i) display.print("*");
  display.display();
}

void showClearedScreen() {
  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(0,0);
  display.println("Cleared");
  display.display();
}

void setup() {
  Serial.begin(115200);
  Wire.begin();
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("Keypad: SSD1306 init fail");
    while (1) delay(100);
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(1);
  display.setCursor(0,0);
  display.println("Keypad Ready");
  display.display();

  WiFi.mode(WIFI_STA);
  Serial.print("Keypad MAC: "); Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) { Serial.println("Keypad: ESP-NOW init fail"); return; }
  esp_now_register_send_cb(onSent);
  esp_now_register_recv_cb(onRecv);

  esp_now_peer_info_t peer; memset(&peer,0,sizeof(peer));
  memcpy(peer.peer_addr, MAC_VEHICLE, 6);
  peer.channel = 0; peer.encrypt = false;
  esp_err_t r = esp_now_add_peer(&peer);
  if (r != ESP_OK) Serial.printf("Keypad: add peer failed %d\n", r);
}

void loop() {
  unsigned long now = millis();

  // clear "Cleared" after showing for a short time
  if (clearedShownAt != 0 && now - clearedShownAt >= CLEARED_SHOW_MS) {
    clearedShownAt = 0;
    // return to password prompt if still in password mode
    showPasswordScreen(passwordInput);
  }

  char k = keypad.getKey();
  if (passwordMode) {
    if (k) {
      if (k >= '0' && k <= '9') {
        if (passwordInput.length() < 12) {
          passwordInput += k;
        }
        showPasswordScreen(passwordInput);
      } else if (k == '*') {
        passwordInput = "";
        // show "Cleared" briefly
        showClearedScreen();
        clearedShownAt = millis();
      } else if (k == '#') {
        // confirm
        if (passwordInput == CORRECT_PASSWORD) {
          sendPassResp(1); // OKAY
          Serial.println("Keypad: Password correct -> OKAY sent");
        } else {
          sendPassResp(0); // DENY
          Serial.println("Keypad: Password wrong -> DENY sent");
        }
        passwordMode = false;
        passwordInput = "";
        // show telemetry or default screen
        display.clearDisplay();
        display.setTextSize(1);
        display.setCursor(0,0);
        display.println("Waiting...");
        display.display();
      }
    }
  } 
  
  else {
    if (k) {
      Serial.printf("Keypad: Key pressed %c\n", k);
      if (k=='A' || k=='B' || k=='C' || k=='D') {
        sendCMD(k);
        display.clearDisplay();
        display.setTextSize(2);
        display.setCursor(0,0);
        display.println("Cmd Sent:");
        display.println(k);
        display.display();
      }
    }
  }

  delay(1);
}
