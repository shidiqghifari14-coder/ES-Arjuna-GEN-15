// ESP32 as I2C SLAVE, TWO-WAY communication
// 1. Receives the voltage from the STM32
// 2. Turns on the red LED on undervoltage (< 1 V) or overvoltage (> 3 V)
// 3. Prepares a reply that the STM32 reads back
// Wiring: SDA = D21, SCL = D22, red LED = D4

#include <Wire.h>

#define I2C_ADDRESS     0x08   // must match the STM32 code
#define PIN_SDA         21
#define PIN_SCL         22
#define PIN_LED         4      // D4 = GPIO4, red LED

#define UNDERVOLTAGE_MV 1000   // below 1.00 V
#define OVERVOLTAGE_MV  3000   // above 3.00 V
#define REPLY_HEADER    0xAA   // start mark of the reply

volatile int  receivedMV = 0;        // received voltage in millivolts
volatile bool newData    = false;    // true when new data has arrived
unsigned long lastTime   = 0;        // time of the last data / warning

// Called AUTOMATICALLY when the STM32 sends data
void onDataReceived(int length) {
  if (length == 2) {
    int highByteValue = Wire.read();
    int lowByteValue  = Wire.read();
    receivedMV = (highByteValue << 8) | lowByteValue;
    newData = true;
  }

  while (Wire.available()) {         // throw away any leftover bytes
    Wire.read();
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  // Set up the LED, then blink twice as a test
  pinMode(PIN_LED, OUTPUT);
  for (int i = 0; i < 2; i++) {
    digitalWrite(PIN_LED, HIGH);
    delay(300);
    digitalWrite(PIN_LED, LOW);
    delay(300);
  }

  Wire.onReceive(onDataReceived);    // register the function first

  if (Wire.begin((uint8_t)I2C_ADDRESS, PIN_SDA, PIN_SCL, 100000)) {
    Serial.println("OK: I2C slave ready, waiting for data...");
  } else {
    Serial.println("FAILED: could not start I2C");
  }
}

void loop() {
  if (newData) {
    newData = false;
    lastTime = millis();
    int mV = receivedMV;

    // ===== A. CHECK THE THRESHOLDS =====
    uint8_t status = 0;              // 0 = normal
    if (mV < UNDERVOLTAGE_MV) {
      status = 1;                    // 1 = undervoltage
    } else if (mV > OVERVOLTAGE_MV) {
      status = 2;                    // 2 = overvoltage
    }

    // ===== B. RED LED: on when NOT normal =====
    digitalWrite(PIN_LED, status != 0 ? HIGH : LOW);

    // ===== C. PREPARE THE REPLY for the STM32 =====
    uint8_t reply[4];
    reply[0] = REPLY_HEADER;
    reply[1] = status;
    reply[2] = mV >> 8;              // voltage high byte
    reply[3] = mV & 0xFF;            // voltage low byte
    Wire.slaveWrite(reply, 4);       // stored until the STM32 reads it

    // ===== D. PRINT =====
    Serial.print("Voltage: ");
    Serial.print(mV / 1000.0, 3);
    Serial.print(" V | ");
    if (status == 1) {
      Serial.println("UNDERVOLTAGE | LED: ON");
    } else if (status == 2) {
      Serial.println("OVERVOLTAGE | LED: ON");
    } else {
      Serial.println("NORMAL | LED: OFF");
    }
  }

  // No data for 2 seconds: turn the LED off and report it
  if (millis() - lastTime > 2000) {
    digitalWrite(PIN_LED, LOW);
    Serial.println("No data from STM32 yet...");
    lastTime = millis();
  }
}
