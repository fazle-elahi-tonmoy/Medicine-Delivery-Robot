void line_follow() {

  //obstacle detection
  if (millis() - sonarMillis > 100) {
    int distance = readUltrasonic(TRIG_PIN, ECHO_PIN);
    if (distance < 10) {
      if (!obstacleDetected) {
        Serial.println("***Obstacle Detected***");
        obstacleDetected = 1;
      }
    }

    else {
      if (obstacleDetected) {
        obstacleDetected = 0;
        Serial.println("***Resuming Run***");
        delay(1000);
      }
    }
    sonarMillis = millis();
  }

  if (obstacleDetected) {
    motor(0, 0);
    return;
  }

  reading();
  if (sensor == B001100) motor(speed, speed);
  else if (sensor == B001000) motor(speed - 50, speed);
  else if (sensor == B011000) {
    motor(speed - 100, speed);
  } else if (sensor == B010000) motor(speed - 150, speed);
  else if (sensor == B110000) motor(speed - 300, speed);
  else if (sensor == B100000) motor(speed - 400, speed);
  else if (sensor == B000100) motor(speed, speed - 50);
  else if (sensor == B000110) motor(speed, speed - 100);
  else if (sensor == B000010) motor(speed, speed - 150);
  else if (sensor == B000011) motor(speed, speed - 300);
  else if (sensor == B000001) motor(speed, speed - 400);

//remember what was the last logic before exiting the line
  if ((s[5] || s[4]) && !s[0]) turn = 'l';
  if ((s[0] || s[1]) && !s[5]) turn = 'r';


//do something if the robot goes into empty space
  if (sensor = 0) {
    if (turn == 'l') motor(-250, 250);
    if (turn == 'r') motor(250, -250);
  }
}