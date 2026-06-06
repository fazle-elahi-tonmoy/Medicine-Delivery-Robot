void reading() {
  sensor = 0;
  sum = 0;
  for (int i = 5; i >= 0; i--) {
    s[i] = analogRead(sensor_pin[i]);
    (s[i] > mid_value) ? s[i] = 1 : s[i] = 0;
    sensor += s[i] * base[i];
    // Serial.print(s[i]);
    // Serial.print("   ");
  }
  // Serial.println(sensor, BIN);
}

int readUltrasonic(int trig, int echo) {
  pinMode(trig, OUTPUT);
  pinMode(echo, INPUT);
  digitalWrite(trig, LOW);
  delayMicroseconds(2);
  digitalWrite(trig, HIGH);
  delayMicroseconds(10);
  digitalWrite(trig, LOW);
  long d = pulseIn(echo, HIGH, 5000);
  if (d == 0) return 100;
  int dist = (d * 0.017);
  return dist;
}