// ESP32 TWO-WAY UART with the STM32
// Wiring: STM32 PA9  -> D16 (RX2)
//         STM32 PA10 -> D17 (TX2)
//         GND -> GND,  red LED on D4

#define PIN_RX   16     // receives from the STM32
#define PIN_TX   17     // sends to the STM32
#define PIN_LED   4     // red LED

unsigned long lastTime = 0;   // time of the last data / warning

void setup() {
  Serial.begin(115200);                               // to the Serial Monitor (USB)
  Serial2.begin(115200, SERIAL_8N1, PIN_RX, PIN_TX);  // to the STM32

  pinMode(PIN_LED, OUTPUT);
  Serial.println("Waiting for data...");
}

void loop() {
  // Has the STM32 sent something?
  if (Serial2.available()) {

    // 1. RECEIVE one line, for example "V:1650"
    String text = Serial2.readStringUntil('\n');

    if (text.startsWith("V:")) {
      int mV = text.substring(2).toInt();   // number after "V:" (millivolts)
      float volt = mV / 1000.0;             // change to volts
      lastTime = millis();

      // 2. CHECK THE THRESHOLDS
      int status = 0;                       // 0 = normal
      if (volt < 1.0) status = 1;           // 1 = undervoltage
      if (volt > 3.0) status = 2;           // 2 = overvoltage

      // 3. RED LED: on when NOT normal
      digitalWrite(PIN_LED, status != 0 ? HIGH : LOW);

      // 4. SEND the reply, always 8 characters, for example "S0V1650"
      Serial2.printf("S%dV%04d\n", status, mV);

      // 5. SHOW on the Serial Monitor
      Serial.print("Voltage: ");
      Serial.print(volt, 3);
      Serial.println(" V");

      Serial.print("Status : ");
      if (status == 0) Serial.println("NORMAL");
      if (status == 1) Serial.println("UNDERVOLTAGE");
      if (status == 2) Serial.println("OVERVOLTAGE");
      Serial.println();
    }
  }

  // No data for 2 seconds
  if (millis() - lastTime > 2000) {
    digitalWrite(PIN_LED, LOW);
    Serial.println("No data from STM32 yet...");
    lastTime = millis();
  }
}
