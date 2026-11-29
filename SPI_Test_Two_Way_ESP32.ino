// ESP32 TWO-WAY CAN communication (MCP2515 module)
// 1. Receives the voltage from the STM32
// 2. Turns on the blue LED if the voltage is above 2.5 V
// 3. Sends the LED status back to the STM32
// Library: mcp2515 by autowp

#include <SPI.h>
#include <mcp2515.h>

// ===== MCP2515 module pins =====
#define PIN_SCK  18    // to SCK
#define PIN_SO   19    // to SO
#define PIN_SI   23    // to SI
#define PIN_CS    5    // to CS

// ===== LED pin =====
#define PIN_LED   4    // D4 = GPIO4, to the blue LED

// ===== Settings =====
#define ID_VOLTAGE    0x123   // message FROM the STM32
#define ID_REPLY      0x124   // message TO the STM32
#define THRESHOLD_MV  2500    // threshold 2.5 V = 2500 millivolts

MCP2515 mcp2515(PIN_CS, 1000000, &SPI);

struct can_frame rxMessage;      // received message
struct can_frame txMessage;      // message to send
unsigned long lastTime = 0;      // time of the last message / warning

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

  // Set up SPI and the MCP2515
  SPI.begin(PIN_SCK, PIN_SO, PIN_SI, -1);
  mcp2515.reset();

  if (mcp2515.setBitrate(CAN_500KBPS, MCP_8MHZ) != MCP2515::ERROR_OK) {
    Serial.println("FAILED: MCP2515 not responding, check SPI wiring and power");
    while (true) {
      delay(1000);
    }
  }

  mcp2515.setNormalMode();
  Serial.println("OK: MCP2515 connected, waiting for data...");
}

void loop() {
  // ===== A. RECEIVE from the STM32 =====
  if (mcp2515.readMessage(&rxMessage) == MCP2515::ERROR_OK) {

    if (rxMessage.can_id == ID_VOLTAGE && rxMessage.can_dlc == 2) {

      lastTime = millis();

      // Combine 2 bytes into a millivolt value
      int mV = (rxMessage.data[0] << 8) | rxMessage.data[1];

      // ===== B. CHECK THE VOLTAGE THRESHOLD =====
      bool ledOn = (mV > THRESHOLD_MV);     // true if above 2.5 V
      digitalWrite(PIN_LED, ledOn ? HIGH : LOW);

      // ===== C. SEND A REPLY to the STM32 =====
      txMessage.can_id  = ID_REPLY;
      txMessage.can_dlc = 3;                      // 3 data bytes
      txMessage.data[0] = ledOn ? 1 : 0;          // LED status
      txMessage.data[1] = rxMessage.data[0];      // voltage high byte
      txMessage.data[2] = rxMessage.data[1];      // voltage low byte

      bool sent = (mcp2515.sendMessage(&txMessage) == MCP2515::ERROR_OK);

      // ===== D. PRINT =====
      Serial.print("Voltage: ");
      Serial.print(mV / 1000.0, 2);
      Serial.print(" V | LED: ");
      Serial.print(ledOn ? "ON" : "OFF");
      Serial.print(" | Reply: ");
      Serial.println(sent ? "queued" : "FAILED");
    }
  }

  // No data for 2 seconds: turn the LED off and report it
  if (millis() - lastTime > 2000) {
    digitalWrite(PIN_LED, LOW);
    Serial.println("No data from STM32 yet...");
    lastTime = millis();
  }
}
