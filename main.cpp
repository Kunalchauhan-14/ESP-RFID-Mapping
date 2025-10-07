#include <SPI.h>
#include <MFRC522.h>
#include <BleKeyboard.h>

// LED Pin Definitions
#define PinReady   2     
#define PinScan    13    
#define PinError   12

// RC522 Pins
#define SS_PIN     5     // SDA
#define RST_PIN    22    // RST

// SPI Bus for ESP32
#define SPI_SCK    18
#define SPI_MISO   19
#define SPI_MOSI   23

BleKeyboard bleKeyboard("vmsnfc", "ESP32", 100);  // Name, Manufacturer, Battery level
MFRC522 rfid(SS_PIN, RST_PIN);
String PrevUID = "";

// Blink utility
void Blink(int pin, int duration) {
  digitalWrite(pin, HIGH);
  delay(duration);
  digitalWrite(pin, LOW);
}

void setup() {
  Serial.begin(115200);
  delay(1000);  //  Allow BLE to initialize

  // LED Pins
  pinMode(PinReady, OUTPUT);
  pinMode(PinScan, OUTPUT);
  pinMode(PinError, OUTPUT);

  // Initialize SPI for RFID
  SPI.begin(SPI_SCK, SPI_MISO, SPI_MOSI);
  rfid.PCD_Init();

  // Initialize BLE Keyboard
  bleKeyboard.begin();

  Serial.println("System ready. Waiting for BLE connection and card...");
}

void loop() {
  digitalWrite(PinReady, LOW);

  if (bleKeyboard.isConnected()) {
    digitalWrite(PinError, LOW);
    Blink(PinReady, 100);  // Show that system is connected

    if (rfid.PICC_IsNewCardPresent() && rfid.PICC_ReadCardSerial()) {
      String uid = "";
      for (byte i = 0; i < rfid.uid.size; i++) {
        char buf[3];
        sprintf(buf, "%02X", rfid.uid.uidByte[i]);
        uid += buf;
      }

      // Prevent sending same UID repeatedly
      if (uid != PrevUID) {
        Serial.println("UID: " + uid);
        bleKeyboard.print(uid);
        bleKeyboard.println(); // Press Enter
        PrevUID = uid;
        Blink(PinScan, 100); // Green blink for success
      } else {
        Blink(PinError, 300); // Red blink for duplicate
      }

      delay(100); // Debounce
      rfid.PICC_HaltA();
      rfid.PCD_StopCrypto1();
    }
  } else {
    Serial.println("Waiting for BLE connection...");
    Blink(PinError, 300); // Red blink for not connected
    delay(1000);
  }
}

