void openBothDoors() {
  servo1.write(0);    // door1 open
  servo2.write(100);  // door2 open
  doorOpenedAt = millis();
  Serial.println("Vehicle: openBothDoors()");
}

void closeBothDoors() {
  servo1.write(105);
  servo2.write(10);
  Serial.println("Vehicle: closeBothDoors()");
}