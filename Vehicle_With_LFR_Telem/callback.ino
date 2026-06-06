void onDataSent(const esp_now_send_info_t *info, esp_now_send_status_t status) {
  Serial.print("Vehicle: onDataSent status: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Success" : "Fail");
}

void onDataRecv(const esp_now_recv_info_t *info, const uint8_t *incomingData, int len)  {
  // try structured message first (size match)
  if (len == (int)sizeof(msg_t)) {
    msg_t m;
    memcpy(&m, incomingData, sizeof(m));
    Serial.printf("Vehicle: Received STRUCT msg type=%u cmd=%c pos=%c passRes=%u\n",
                  m.type, m.cmd, m.pos, (unsigned)m.passResult);

    if (m.type == MSG_CMD) {
      char cmd = m.cmd;
      Serial.printf("Vehicle: STRUCT CMD %c\n", cmd);
      // map commands to start/final
      if (cmd == 'A') {
        startTarget = 'F';  // first go to pharmacy
        finalTarget = 'H';  // then hospital 1
        isPharmacyPickup = true;
      }

      else if (cmd == 'B') {
        startTarget = 'F';  // first go to pharmacy
        finalTarget = 'h';  // then hospital 2
        isPharmacyPickup = true;
      }

      else if (cmd == 'C') {
        startTarget = 'H';
        finalTarget = 'h';
        isPharmacyPickup = false;
      }

      else if (cmd == 'D') {
        startTarget = 'h';
        finalTarget = 'H';
        isPharmacyPickup = false;
      }

      else return;
      // start journey
      digitalWrite(RELAY_COOLING, HIGH);
      vstate = VS_MOVING_TO_START;
      stateMillis = millis();
      requestSentToPharmacy = false;
      jobDoneFlag = false;
      passApproved = false;
      Serial.printf("Vehicle: Start journey -> startTarget=%c finalTarget=%c pharmacy=%d\n", startTarget, finalTarget, isPharmacyPickup ? 1 : 0);
    }

    else if (m.type == MSG_POSITION) {
      // Node tells vehicle that node sees vehicle (so vehicle treat it like arrived)
      char reported = m.pos;
      Serial.printf("Vehicle: STRUCT POSITION reported = %c\n", reported);
      currentPosition = reported;

      // handle arrival logic below (we'll use current state)
      if (vstate == VS_MOVING_TO_START && reported == startTarget) {
        vstate = VS_AT_START_OPEN_SEQUENCE;
        motor(0, 0);
        stateMillis = millis();
        Serial.println("Vehicle: Arrived at startTarget -> AT_START_OPEN_SEQUENCE");

      }

      else if (vstate == VS_MOVING_TO_DROP && reported == finalTarget) {
        vstate = VS_ARRIVED_AT_DROP_WAIT_PASS;
        motor(0, 0);
        stateMillis = millis();
        Serial.println("Vehicle: Arrived at drop -> ARRIVED_AT_DROP_WAIT_PASS");
        sendPassRequestToKeypad(reported);
      }
    }

    else if (m.type == MSG_JOB_DONE) {
      Serial.println("Vehicle: STRUCT JOB_DONE received");
      jobDoneFlag = true;
      stateMillis = millis();
    }

    else if (m.type == MSG_PASS_RESP) {
      if (m.passResult == 1) {
        passApproved = true;
        Serial.println("Vehicle: STRUCT PASS_RESP -> OKAY");
        if (vstate == VS_ARRIVED_AT_DROP_WAIT_PASS) vstate = VS_WAIT_FOR_IR_AND_OPEN;
      }

      else {
        passApproved = false;
        Serial.println("Vehicle: STRUCT PASS_RESP -> DENY");
      }
    }
    return;
  }

  // else treat as string (compatibility)
  String s;
  s.reserve(len + 1);
  for (int i = 0; i < len; i++) s += (char)incomingData[i];
  Serial.print("Vehicle: Received STRING msg -> ");
  Serial.println(s);
}