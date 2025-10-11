#include <Servo.h>
#define RELAY_PIN 7
#define SERVO_PIN 9
Servo boxlid;
void setup() {
  Serial.begin(9600);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);
  boxlid.attach(SERVO_PIN);
  boxlid.write(0);
}
void loop() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd == "OPEN") {
      digitalWrite(RELAY_PIN, HIGH);
      delay(3000);
      boxlid.write(90);
      delay(5000);
    }
  }
}
