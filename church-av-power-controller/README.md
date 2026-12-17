# Church AV Power Controller

ESP32-based controller for powering the Dockyard church AV system on and off from two physical buttons.

## Intended operation

- Press **ON**: send the configured power-on command to the distribution/control equipment.
- Press **OFF**: send the configured power-off command.
- Use the LEDs to show the last requested state and whether the most recent command succeeded.
- Keep the control path local to the church network; no cloud service is required.

## Important hardware assumption

The exact command path still needs confirming against the installed equipment. This project deliberately keeps the transport configurable because an Extron system may expose one or more of:

1. TCP/IP control to an Extron processor or distribution unit.
2. RS-232 from the ESP32 through an isolated RS-232 interface.
3. RS-232 commands sent onward by an Extron unit to each display.

An ESP32 GPIO must **not** be connected directly to an RS-232 port. Use a proper 3.3 V UART-to-RS-232 transceiver, ideally with isolation where practical.

Before connecting the controller, record:

- Extron model and firmware.
- Display/projector make and model.
- Whether the distribution unit accepts TCP, UDP, or RS-232 control.
- Baud rate, parity, stop bits, handshaking, line termination, and command syntax.
- Whether a command is broadcast to all outputs or must be addressed per display.

## Suggested physical controls

| Function | ESP32 pin | Hardware |
|---|---:|---|
| ON button | GPIO 25 | Normally-open momentary button to GND |
| OFF button | GPIO 26 | Normally-open momentary button to GND |
| ON/status LED | GPIO 27 | LED with suitable resistor, or illuminated button input |
| OFF/status LED | GPIO 14 | LED with suitable resistor, or illuminated button input |
| RS-232 UART TX | GPIO 17 | Through a UART-to-RS-232 transceiver only |
| RS-232 UART RX | GPIO 16 | Through a UART-to-RS-232 transceiver only |

The firmware uses internal pull-ups, so the buttons are active when pulled to ground. Pins are examples and must be checked against the selected ESP32 board.

The firmware uses a W5500 Ethernet module for the Extron network path. The ESP32
also creates its own local Wi-Fi access point, so a phone can connect directly
without relying on the church Wi-Fi service.

The installed Extron DTP HD DA8 4K 330 is documented at LAN address
`10.0.1.25`. Official documentation confirms SIS over TCP port `23` or SSH
port `22023`, plus TCP ports `2001`-`2008` for RS-232 insertion. Output N maps
to TCP port `2000+N`. This makes the
DA8 the preferred first network control target for reaching the DTP receiver
RS-232 ports. Do not place credentials in this repository.

The Extron IPL Pro CR88 is also present at LAN address `10.0.1.27`. It is
associated with screen/curtain relays and the fire-alarm input path. Its login
credentials are intentionally excluded from project files.

Two Extron DMP 128C AT units are present at LAN addresses `10.0.1.23` and
`10.0.1.24`, providing the audio processing/mute functions. Their credentials
are intentionally excluded from project files.

The remote display/projector endpoints use Extron DTP HDMI 4K 330 Rx
receivers. These receive the DTP signal from the DA8 and break out HDMI plus
RS-232 to the NEC displays/projector.

The current video path uses an Extron MPS 602 SA media presentation
switcher/scaler in place of the failed CrossPoint. It is part of the live AV
signal path, but is separate from the proposed ESP32 power-control function.

## Current firmware state

`src/main.cpp` is the PlatformIO entry point and includes the Arduino-IDE-compatible
implementation in `src/church_av_power_controller/church_av_power_controller.ino`,
which is structured around a wired Ethernet
connection to the DTP HD DA8 4K 330. It includes:

- Debounced ON and OFF buttons.
- Long-press protection against accidental activation.
- A command lockout between requests.
- Status LEDs.
- W5500 Ethernet transport using DHCP.
- DA8 RS-232 insertion targets at TCP ports `2001`-`2008`.
- Confirmed NEC X552S binary power commands for monitor ID `01`.
- Confirmed NEC NP-PH1400U binary HDMI and ON/OFF commands on output 7 / TCP `2007`.
- Planned local Wi-Fi access point: `CHDT-Church-AV-Control`.
- Local HTTP API: `GET /api/status`, `POST /api/power/on`, and
  `POST /api/power/off`.
- Non-invasive DA8 network test: `GET /api/test/da8` checks TCP port 23 without
  sending an AV control command.
- Serial diagnostics.

The default mode remains **simulation**. This is intentional: the remaining
physical endpoint mapping and projector command behaviour still need testing.
On-site testing has already confirmed the DA8 insertion map and successful
power ON/OFF control of the stage-right TV on output 6 / TCP port 2006.

The ESP32 provides the phone control API over its own Wi-Fi access point. The
SSID is `CHDT-Church-AV-Control`; the deployment password must be set locally
and must not be committed to Git. The default access-point address is normally
`192.168.4.1`. The phone sends commands to the ESP32, while the ESP32 sends the
Extron traffic over its wired Ethernet connection.

The current firmware still reports simulation results and does not transmit
live AV commands. The static phone interface in `web/` is the design prototype;
embedding it in the ESP32 will be the next step once the API has been tested.

## Temporary laptop demonstration tool

While the W5500 module is pending, the confirmed commands can be demonstrated
from a Windows laptop on the church LAN using
`tools/church-av-control.ps1`. Run it in PowerShell with:

```powershell
Set-ExecutionPolicy -Scope Process Bypass
.\tools\church-av-control.ps1
```

The tool controls the currently identified active TV outputs 3, 5, and 6
(TCP ports `2003`, `2005`, and `2006`) and the projector on output 7 / TCP
port `2007`. It is a temporary demonstration tool; the ESP32 remains the
intended permanent controller.

## Commissioning sequence

1. Confirm the W5500 module pinout and church LAN/VLAN access.
2. Confirm the DA8 RS-232 insertion port-to-DTP-output mapping.
3. Test SIS login and harmless DA8 queries manually.
4. Test one NEC receiver path with a serial monitor before live power control.
5. Confirm the NEC device IDs and serial settings.
6. Enable live mode and test one non-critical display first.
7. Confirm that OFF cannot be triggered by a stuck or bouncing button.
8. Label the controller and provide a local fallback for operating the AV system.

## Future additions

- Static-IP configuration after the church network details are confirmed.
- A small web status page showing command result and last action.
- Feedback polling from the displays rather than showing only the last requested state.
- Watchdog and startup-safe behaviour.
- Enclosure, labelled buttons, fused power supply, and a documented reset procedure.
