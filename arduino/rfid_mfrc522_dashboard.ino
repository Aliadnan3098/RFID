/*
  =============================================================================
  RFID ACCESS CONTROLLER - ARDUINO UNO / NANO FIRMWARE
  =============================================================================
  Compatible with: Arduino Uno, Arduino Nano, Arduino Pro Mini, Arduino Mega
  RFID Module    : MFRC522 (13.56 MHz RFID / NFC Reader)
  Actuator       : Relay Module (or SG90 Servo) for Electric Strike / Solenoid
  Indicators     : Green LED (Access Granted), Red LED (Access Denied), Buzzer
  Communication  : USB Serial @ 9600 baud (Web Serial API compatible)
  
  WIRING GUIDE (RC522 -> Arduino Uno/Nano):
  -------------------------------------------------------------
  RC522 Pin       Arduino Pin     Notes
  -------------------------------------------------------------
  VCC             3.3V            *** DO NOT CONNECT TO 5V (Damages RC522) ***
  RST             D9              Configurable via RST_PIN
  GND             GND             Ground
  MISO            D12             Hardware SPI MISO
  MOSI            D11             Hardware SPI MOSI
  SCK             D13             Hardware SPI SCK
  SDA (SS)        D10             Configurable via SS_PIN
  
  OPTIONAL OUTPUT PINS:
  -------------------------------------------------------------
  RELAY_PIN       D7              Active LOW/HIGH Relay for Lock
  SERVO_PIN       D3              Optional Servo PWM pin
  LED_GREEN       D4              Access Granted Indicator
  LED_RED         D5              Access Denied / System Indicator
  BUZZER_PIN      D6              Audible feedback buzzer
  =============================================================================
*/

#include <SPI.h>
#include <MFRC522.h>

// PIN DEFINITIONS
#define SS_PIN          10
#define RST_PIN         9
#define RELAY_PIN       7
#define LED_GREEN       4
#define LED_RED         5
#define BUZZER_PIN      6

// RELAY CONFIGURATION (Most 5V relay boards are active-LOW)
#define RELAY_ACTIVE    LOW
#define RELAY_INACTIVE  HIGH

// Instantiation of MFRC522 reader
MFRC522 mfrc522(SS_PIN, RST_PIN);

// State tracking variables
bool isDoorUnlocked = false;
unsigned long unlockTimestamp = 0;
unsigned long autoRelockDuration = 10000; // Auto-relock after 10 seconds if unlocked
bool autoRelockEnabled = false;
unsigned long lastScanTimestamp = 0;
String lastScannedUID = "";

void setup() {
  // Initialize USB Serial Communication
  Serial.begin(9600);
  while (!Serial && millis() < 3000); // Wait for serial port ready

  // Initialize Hardware SPI Bus and MFRC522
  SPI.begin();
  mfrc522.PCD_Init();
  delay(10);

  // Configure output pins
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  // Initial State: Locked
  digitalWrite(RELAY_PIN, RELAY_INACTIVE);
  digitalWrite(LED_GREEN, LOW);
  digitalWrite(LED_RED, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  // Power-on self-test beep & LED flash
  digitalWrite(LED_GREEN, HIGH);
  digitalWrite(LED_RED, HIGH);
  tone(BUZZER_PIN, 2000, 100);
  delay(150);
  digitalWrite(LED_GREEN, LOW);
  digitalWrite(LED_RED, LOW);

  // Send startup banner to Web Serial Dashboard
  Serial.println(F("SYSTEM:READY"));
  Serial.println(F("STATUS:LOCKED"));
}

void loop() {
  // 1. Check for incoming commands from Web Serial Dashboard
  checkSerialCommands();

  // 2. Handle automatic re-lock timer if door was pulse-unlocked
  if (isDoorUnlocked && autoRelockEnabled && (millis() - unlockTimestamp >= autoRelockDuration)) {
    lockDoor();
    autoRelockEnabled = false;
  }

  // 3. Check for new RFID / NFC Card Tap
  checkRFIDCard();
}

/**
 * Scan for cards on the MFRC522 reader
 */
void checkRFIDCard() {
  // Look for new cards
  if (!mfrc522.PICC_IsNewCardPresent()) {
    return;
  }

  // Select one of the cards
  if (!mfrc522.PICC_ReadCardSerial()) {
    return;
  }

  // Format Card UID as hex string e.g., "A4 7B 19 0C"
  String uidString = "";
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    if (mfrc522.uid.uidByte[i] < 0x10) {
      uidString += "0";
    }
    uidString += String(mfrc522.uid.uidByte[i], HEX);
    if (i < mfrc522.uid.size - 1) {
      uidString += " ";
    }
  }
  uidString.toUpperCase();

  // Debounce check: Avoid spamming duplicate reads within 1.2 seconds
  unsigned long now = millis();
  if (uidString == lastScannedUID && (now - lastScanTimestamp < 1200)) {
    mfrc522.PICC_HaltA();
    mfrc522.PCD_StopCrypto1();
    return;
  }
  lastScanTimestamp = now;
  lastScannedUID = uidString;

  // Send the UID to Web Serial Dashboard
  // Format: "UID:A4 7B 19 0C"
  Serial.print(F("UID:"));
  Serial.println(uidString);

  // Optional: local audio chirp on physical card detection
  tone(BUZZER_PIN, 2600, 60);

  // Halt PICC and stop encryption on PCD
  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
}

/**
 * Process incoming serial commands from Web Serial Dashboard
 */
void checkSerialCommands() {
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();

    if (cmd.length() == 0) return;

    if (cmd == "UNLOCK" || cmd == "OPEN" || cmd == "GRANTED") {
      unlockDoorPulse(10000); // Unlock for 10 seconds
    }
    else if (cmd == "HOLD_OPEN" || cmd == "UNLOCK_PERMANENT") {
      unlockDoorPermanent();
    }
    else if (cmd == "LOCK" || cmd == "CLOSE") {
      lockDoor();
    }
    else if (cmd == "DENIED" || cmd == "REJECT") {
      triggerAccessDenied();
    }
    else if (cmd == "STATUS" || cmd == "GET_STATUS") {
      Serial.println(isDoorUnlocked ? F("STATUS:UNLOCKED") : F("STATUS:LOCKED"));
    }
    else if (cmd == "PING") {
      Serial.println(F("PONG"));
    }
  }
}

/**
 * Pulse unlock for a set duration (default 5000ms)
 */
void unlockDoorPulse(unsigned long durationMs) {
  isDoorUnlocked = true;
  digitalWrite(RELAY_PIN, RELAY_ACTIVE);
  digitalWrite(LED_GREEN, HIGH);
  digitalWrite(LED_RED, LOW);

  // Access Granted Chime (Two-tone high beep)
  tone(BUZZER_PIN, 1800, 100);
  delay(120);
  tone(BUZZER_PIN, 2400, 150);

  unlockTimestamp = millis();
  autoRelockDuration = durationMs;
  autoRelockEnabled = true;

  Serial.println(F("STATUS:UNLOCKED"));
}

/**
 * Unlock without automatic re-lock
 */
void unlockDoorPermanent() {
  isDoorUnlocked = true;
  autoRelockEnabled = false;
  digitalWrite(RELAY_PIN, RELAY_ACTIVE);
  digitalWrite(LED_GREEN, HIGH);
  digitalWrite(LED_RED, LOW);

  tone(BUZZER_PIN, 2200, 120);
  Serial.println(F("STATUS:UNLOCKED"));
}

/**
 * Secure / Lock the door relay
 */
void lockDoor() {
  isDoorUnlocked = false;
  autoRelockEnabled = false;
  digitalWrite(RELAY_PIN, RELAY_INACTIVE);
  digitalWrite(LED_GREEN, LOW);
  digitalWrite(LED_RED, LOW);

  // Short low tick
  tone(BUZZER_PIN, 1000, 70);
  Serial.println(F("STATUS:LOCKED"));
}

/**
 * Trigger visual and acoustic feedback for access denial
 */
void triggerAccessDenied() {
  // Triple red flash and low buzz
  for (int i = 0; i < 3; i++) {
    digitalWrite(LED_RED, HIGH);
    tone(BUZZER_PIN, 450, 90);
    delay(110);
    digitalWrite(LED_RED, LOW);
    delay(80);
  }
  Serial.println(F("STATUS:DENIED_ACK"));
}
