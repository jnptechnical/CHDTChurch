/*
 * CHDT Church AV power controller
 *
 * Starter scaffold. The default mode is simulation. Do not connect to live
 * AV equipment until the Extron/display protocol has been confirmed.
 */

#include <Arduino.h>
#include <WiFi.h>

namespace Pins {
constexpr uint8_t BUTTON_ON = 25;
constexpr uint8_t BUTTON_OFF = 26;
constexpr uint8_t LED_ON = 27;
constexpr uint8_t LED_OFF = 14;
constexpr uint8_t RS232_RX = 16;
constexpr uint8_t RS232_TX = 17;
}

namespace Settings {
constexpr uint32_t SERIAL_BAUD = 115200;
constexpr uint32_t DISPLAY_BAUD = 9600; // Replace with confirmed equipment setting.
constexpr uint32_t DEBOUNCE_MS = 40;
constexpr uint32_t REQUIRED_PRESS_MS = 700;
constexpr uint32_t COMMAND_LOCKOUT_MS = 3000;
constexpr bool SIMULATION_MODE = true;
constexpr bool USE_NETWORK = false;
constexpr char WIFI_SSID[] = "REPLACE_WITH_CHURCH_WIFI";
constexpr char WIFI_PASSWORD[] = "REPLACE_WITH_WIFI_PASSWORD";
constexpr char CONTROL_HOST[] = "192.168.1.100"; // Replace with confirmed Extron/control IP.
constexpr uint16_t CONTROL_PORT = 23;             // Replace with confirmed control port.
}

HardwareSerial displaySerial(2);
WiFiClient controlClient;

struct Button {
  uint8_t pin;
  bool lastReading = HIGH;
  bool stableState = HIGH;
  uint32_t changedAt = 0;
  uint32_t pressedAt = 0;
};

Button onButton{Pins::BUTTON_ON};
Button offButton{Pins::BUTTON_OFF};
uint32_t lastCommandAt = 0;

// Replace these with the verified Extron/display protocol strings.
const uint8_t POWER_ON_COMMAND[] = "REPLACE_WITH_POWER_ON_COMMAND\\r";
const uint8_t POWER_OFF_COMMAND[] = "REPLACE_WITH_POWER_OFF_COMMAND\\r";

void setIndicators(bool onRequested) {
  digitalWrite(Pins::LED_ON, onRequested ? HIGH : LOW);
  digitalWrite(Pins::LED_OFF, onRequested ? LOW : HIGH);
}

bool buttonPressedFor(Button &button) {
  const bool reading = digitalRead(button.pin);
  const uint32_t now = millis();

  if (reading != button.lastReading) {
    button.changedAt = now;
    button.lastReading = reading;
  }

  if (now - button.changedAt >= Settings::DEBOUNCE_MS && reading != button.stableState) {
    button.stableState = reading;
    if (button.stableState == LOW) {
      button.pressedAt = now;
    } else if (button.pressedAt != 0) {
      const uint32_t heldFor = now - button.pressedAt;
      button.pressedAt = 0;
      return heldFor >= Settings::REQUIRED_PRESS_MS;
    }
  }

  return false;
}

bool sendCommand(const uint8_t *command, size_t length, const char *label) {
  if (millis() - lastCommandAt < Settings::COMMAND_LOCKOUT_MS) {
    Serial.println("Command ignored: lockout active");
    return false;
  }

  lastCommandAt = millis();
  Serial.printf("AV command: %s\\n", label);

  if (Settings::SIMULATION_MODE) {
    Serial.println("Simulation mode: command not transmitted");
    return true;
  }

  if (Settings::USE_NETWORK) {
    if (!controlClient.connected() && !controlClient.connect(Settings::CONTROL_HOST, Settings::CONTROL_PORT)) {
      Serial.println("Network control connection failed");
      return false;
    }
    controlClient.write(command, length);
    controlClient.flush();
    return true;
  }

  displaySerial.write(command, length);
  displaySerial.flush();
  return true;
}

void setup() {
  pinMode(Pins::BUTTON_ON, INPUT_PULLUP);
  pinMode(Pins::BUTTON_OFF, INPUT_PULLUP);
  pinMode(Pins::LED_ON, OUTPUT);
  pinMode(Pins::LED_OFF, OUTPUT);
  setIndicators(false);

  Serial.begin(Settings::SERIAL_BAUD);
  displaySerial.begin(Settings::DISPLAY_BAUD, SERIAL_8N1, Pins::RS232_RX, Pins::RS232_TX);

  if (Settings::USE_NETWORK) {
    WiFi.begin(Settings::WIFI_SSID, Settings::WIFI_PASSWORD);
    Serial.print("Connecting to control Wi-Fi");
    const uint32_t deadline = millis() + 15000;
    while (WiFi.status() != WL_CONNECTED && millis() < deadline) {
      delay(250);
      Serial.print('.');
    }
    Serial.println();
    Serial.println(WiFi.status() == WL_CONNECTED ? "Wi-Fi connected" : "Wi-Fi connection failed");
  }

  Serial.println();
  Serial.println("CHDT Church AV power controller");
  Serial.println(Settings::SIMULATION_MODE ? "Mode: SIMULATION" : "Mode: LIVE");
  Serial.println("Hold ON or OFF for 700 ms to issue a command.");
}

void loop() {
  if (buttonPressedFor(onButton)) {
    if (sendCommand(POWER_ON_COMMAND, sizeof(POWER_ON_COMMAND) - 1, "POWER ON")) {
      setIndicators(true);
    }
  }

  if (buttonPressedFor(offButton)) {
    if (sendCommand(POWER_OFF_COMMAND, sizeof(POWER_OFF_COMMAND) - 1, "POWER OFF")) {
      setIndicators(false);
    }
  }

  delay(5);
}
