/*
 * CHDT Church AV power controller
 *
 * Starter scaffold. The default mode is simulation. Do not connect to live
 * AV equipment until the Extron/display protocol has been confirmed.
 */

#include <Arduino.h>
#include <SPI.h>
#include <Ethernet.h>
#include <WiFi.h>
#include <WebServer.h>

namespace Pins {
constexpr uint8_t BUTTON_ON = 25;
constexpr uint8_t BUTTON_OFF = 26;
constexpr uint8_t LED_ON = 27;
constexpr uint8_t LED_OFF = 14;
constexpr uint8_t RS232_RX = 16;
constexpr uint8_t RS232_TX = 17;
constexpr uint8_t ETHERNET_CS = 5; // Typical W5500 module on ESP32 VSPI.
}

namespace Settings {
constexpr uint32_t SERIAL_BAUD = 115200;
constexpr uint32_t DEBOUNCE_MS = 40;
constexpr uint32_t REQUIRED_PRESS_MS = 700;
constexpr uint32_t COMMAND_LOCKOUT_MS = 3000;
constexpr bool SIMULATION_MODE = true;
constexpr char CONTROL_AP_SSID[] = "CHDT-Church-AV-Control";
constexpr char CONTROL_AP_PASSWORD[] = "PASSWORD";
constexpr char DA_IP[] = "10.0.1.25";
constexpr uint16_t DA_PROJECTOR_PORT = 2007;
constexpr uint16_t DA_SCREEN_PORTS[] = {2003, 2004, 2005, 2006};
constexpr uint8_t SCREEN_COUNT = sizeof(DA_SCREEN_PORTS) / sizeof(DA_SCREEN_PORTS[0]);
constexpr uint16_t DA_SIS_PORT = 23;
constexpr uint8_t DEFAULT_NEC_DEVICE_ID = 1;
constexpr uint32_t DA_CONNECT_TIMEOUT_MS = 1500;
}

byte ethernetMac[] = {0x02, 0x43, 0x48, 0x44, 0x54, 0x01};
EthernetClient controlClient;
WebServer webServer(80);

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
bool avPoweredOn = false;
bool commandBusy = false;
String lastAction = "Ready";
String lastNetworkTest = "Not tested";

IPAddress daAddress(10, 0, 1, 25);

// NEC X552S binary external-control frames, monitor ID 1.
const uint8_t necScreenOn[] = {0x01,0x30,0x41,0x30,0x41,0x30,0x43,0x02,0x43,0x32,0x30,0x33,0x44,0x36,0x30,0x30,0x30,0x31,0x03,0x73,0x0D};
const uint8_t necScreenOff[] = {0x01,0x30,0x41,0x30,0x41,0x30,0x43,0x02,0x43,0x32,0x30,0x33,0x44,0x36,0x30,0x30,0x30,0x34,0x03,0x76,0x0D};

// NEC NP-PH1400U binary PC-control frames.
const uint8_t projectorOn[] = {0x02,0x00,0x00,0x00,0x00,0x02};
const uint8_t projectorOff[] = {0x02,0x01,0x00,0x00,0x00,0x03};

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

bool sendToDa(uint16_t port, const uint8_t *command, size_t length, const char *label) {
  Serial.printf("AV command: %s\\n", label);

  if (Settings::SIMULATION_MODE) {
    Serial.println("Simulation mode: command not transmitted");
    return true;
  }

  if (!controlClient.connect(daAddress, port)) {
    Serial.println("DA RS-232 insertion connection failed");
    return false;
  }

  controlClient.setTimeout(Settings::DA_CONNECT_TIMEOUT_MS);
  controlClient.write(command, length);
  controlClient.flush();
  controlClient.stop();
  return true;
}

bool setAvPower(bool on) {
  bool ok = true;
  for (uint8_t screen = 0; screen < Settings::SCREEN_COUNT; ++screen) {
    ok &= sendToDa(Settings::DA_SCREEN_PORTS[screen],
                   on ? necScreenOn : necScreenOff,
                   on ? sizeof(necScreenOn) : sizeof(necScreenOff),
                   on ? "NEC screen ON" : "NEC screen OFF");
  }
  ok &= sendToDa(Settings::DA_PROJECTOR_PORT,
                on ? projectorOn : projectorOff,
                on ? sizeof(projectorOn) : sizeof(projectorOff),
                on ? "NEC projector ON" : "NEC projector OFF");
  return ok;
}

bool requestPower(bool on) {
  if (commandBusy) {
    lastAction = "A command is already in progress";
    return false;
  }

  if (millis() - lastCommandAt < Settings::COMMAND_LOCKOUT_MS) {
    lastAction = "Command lockout active";
    return false;
  }

  commandBusy = true;
  lastCommandAt = millis();
  lastAction = on ? "Powering AV on" : "Powering AV off";
  const bool ok = setAvPower(on);
  commandBusy = false;

  if (ok) {
    avPoweredOn = on;
    lastAction = on ? "AV power-on command sent" : "AV power-off command sent";
    setIndicators(on);
  } else {
    lastAction = "Command failed; check Ethernet and DA8 mapping";
  }

  return ok;
}

String jsonEscape(const String &value) {
  String escaped = value;
  escaped.replace("\\", "\\\\");
  escaped.replace("\"", "\\\"");
  return escaped;
}

void handleStatus() {
  String json = "{";
  json += "\"simulation\":" + String(Settings::SIMULATION_MODE ? "true" : "false");
  json += ",\"poweredOn\":" + String(avPoweredOn ? "true" : "false");
  json += ",\"busy\":" + String(commandBusy ? "true" : "false");
  json += ",\"fireInput\":\"unknown\"";
  json += ",\"lastAction\":\"" + jsonEscape(lastAction) + "\"";
  json += ",\"lastNetworkTest\":\"" + jsonEscape(lastNetworkTest) + "\"";
  json += ",\"apIp\":\"" + WiFi.softAPIP().toString() + "\"";
  json += ",\"ethernetIp\":\"" + Ethernet.localIP().toString() + "\"";
  json += ",\"daIp\":\"" + daAddress.toString() + "\"";
  json += ",\"screenPorts\":\"2003,2004,2005,2006\"";
  json += ",\"projectorPort\":" + String(Settings::DA_PROJECTOR_PORT);
  json += "}";
  webServer.send(200, "application/json", json);
}

void handlePower(bool on) {
  const bool ok = requestPower(on);
  String json = "{\"ok\":" + String(ok ? "true" : "false");
  json += ",\"poweredOn\":" + String(avPoweredOn ? "true" : "false");
  json += ",\"message\":\"" + jsonEscape(lastAction) + "\"}";
  webServer.send(ok ? 200 : 409, "application/json", json);
}

void handleDa8Test() {
  EthernetClient testClient;
  const bool reachable = testClient.connect(daAddress, Settings::DA_SIS_PORT);
  if (reachable) {
    testClient.stop();
    lastNetworkTest = "DA8 TCP port 23 reachable";
  } else {
    lastNetworkTest = "DA8 TCP port 23 unavailable";
  }

  String json = "{\"reachable\":" + String(reachable ? "true" : "false");
  json += ",\"message\":\"" + jsonEscape(lastNetworkTest) + "\"}";
  webServer.send(reachable ? 200 : 503, "application/json", json);
}

void handleRoot() {
  static const char page[] PROGMEM = R"rawliteral(
<!doctype html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>CHDT Church AV Control</title><style>
body{font-family:system-ui,sans-serif;background:#081015;color:#f3f7f8;max-width:620px;margin:0 auto;padding:22px}
section{background:#17252d;border:1px solid #29404a;border-radius:16px;padding:20px;margin:14px 0}
h1{font-size:1.7rem}button{width:49%;min-height:60px;border:0;border-radius:12px;font-weight:800;font-size:1rem}
#on{background:#43d17b}#off{background:#ff6b6b}.muted{color:#9ab0b8}button:disabled{opacity:.45}
</style></head><body><h1>Church AV Control</h1>
<section><p class="muted">AV SYSTEM</p><h2 id="state">Checking...</h2><p id="message" class="muted">Connecting to controller</p>
<button id="on">TURN AV ON</button> <button id="off">TURN AV OFF</button></section>
<section><p><b>Network</b></p><p id="network" class="muted">Reading status...</p></section>
<script>
const state=document.querySelector('#state'),message=document.querySelector('#message'),network=document.querySelector('#network'),on=document.querySelector('#on'),off=document.querySelector('#off');
async function refresh(){try{const r=await fetch('/api/status');const s=await r.json();state.textContent=s.poweredOn?'ON':'OFF';message.textContent=s.lastAction;network.textContent='Ethernet '+s.ethernetIp+' → DA8 '+s.daIp+':'+s.daPort;on.disabled=s.busy||s.poweredOn;off.disabled=s.busy||!s.poweredOn}catch(e){message.textContent='Controller status unavailable'}}
async function command(path){on.disabled=true;off.disabled=true;message.textContent='Sending command...';try{const r=await fetch(path,{method:'POST'});const s=await r.json();message.textContent=s.message}catch(e){message.textContent='Command request failed'}refresh()}
on.onclick=()=>command('/api/power/on');off.onclick=()=>command('/api/power/off');refresh();setInterval(refresh,3000);
</script></body></html>)rawliteral";
  webServer.send(200, "text/html", page);
}

void startWebApi() {
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(Settings::CONTROL_AP_SSID, Settings::CONTROL_AP_PASSWORD)) {
    Serial.println("Wi-Fi access point failed to start");
  }

  webServer.on("/", HTTP_GET, handleRoot);
  webServer.on("/api/status", HTTP_GET, handleStatus);
  webServer.on("/api/power/on", HTTP_POST, []() { handlePower(true); });
  webServer.on("/api/power/off", HTTP_POST, []() { handlePower(false); });
  webServer.on("/api/test/da8", HTTP_GET, handleDa8Test);
  webServer.onNotFound([]() { webServer.send(404, "application/json", "{\"error\":\"Not found\"}"); });
  webServer.begin();
}

void setup() {
  pinMode(Pins::BUTTON_ON, INPUT_PULLUP);
  pinMode(Pins::BUTTON_OFF, INPUT_PULLUP);
  pinMode(Pins::LED_ON, OUTPUT);
  pinMode(Pins::LED_OFF, OUTPUT);
  setIndicators(false);

  Serial.begin(Settings::SERIAL_BAUD);
  SPI.begin();
  Ethernet.init(Pins::ETHERNET_CS);
  Ethernet.begin(ethernetMac); // DHCP; use Ethernet.begin(mac, ip) after confirming the LAN settings.
  delay(1000);
  startWebApi();

  Serial.println();
  Serial.println("CHDT Church AV power controller");
  Serial.println(Settings::SIMULATION_MODE ? "Mode: SIMULATION" : "Mode: LIVE");
  Serial.print("Ethernet IP: ");
  Serial.println(Ethernet.localIP());
  Serial.print("DA target: ");
  Serial.println(daAddress);
  Serial.println("Screen ports: 2003, 2004, 2005, 2006");
  Serial.println("Projector port: 2007");
  Serial.print("Control AP: ");
  Serial.print(Settings::CONTROL_AP_SSID);
  Serial.print(" / ");
  Serial.println(WiFi.softAPIP());
  Serial.println("Hold ON or OFF for 700 ms to issue a command.");
}

void loop() {
  webServer.handleClient();
  Ethernet.maintain();

  if (buttonPressedFor(onButton)) {
    requestPower(true);
  }

  if (buttonPressedFor(offButton)) {
    requestPower(false);
  }

  delay(5);
}
