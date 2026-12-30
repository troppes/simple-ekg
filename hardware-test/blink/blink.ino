const int LED_PIN = 2;

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
}

void loop() {
  digitalWrite(LED_PIN, HIGH);
  Serial.printf("alive, t=%lums, LED=ON\n", millis());
  delay(1000);

  digitalWrite(LED_PIN, LOW);
  Serial.printf("alive, t=%lums, LED=OFF\n", millis());
  delay(1000);
}
