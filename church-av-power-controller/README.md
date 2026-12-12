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

The scaffold also contains a disabled TCP client path. Set `USE_NETWORK` to `true`, then provide the church Wi-Fi credentials, control IP, port, and verified command strings when the network interface has been confirmed.

The installed Extron DTP HD DA8 4K 330 is documented at LAN address
`10.0.1.25`. Official documentation confirms SIS over TCP port `23` or SSH
port `22023`, plus TCP ports `2001`–`2004` for RS-232 insertion. This makes the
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

`src/church_av_power_controller.ino` is a safe starter scaffold. It includes:

- Debounced ON and OFF buttons.
- Long-press protection against accidental activation.
- A command lockout between requests.
- Status LEDs.
- A selectable transport placeholder.
- Serial diagnostics.

The default transport is **simulation**. This is intentional: the real Extron/display command strings must be verified before enabling live control.

## Commissioning sequence

1. Identify the control interface and obtain the manufacturer protocol documents.
2. Test the commands manually with a USB/RS-232 adapter or TCP terminal.
3. Set the command strings and transport in the firmware.
4. Test with one non-critical display first.
5. Confirm that OFF cannot be triggered by a stuck or bouncing button.
6. Label the controller and provide a local fallback for operating the AV system.

## Future additions

- Ethernet support using an ESP32 Ethernet board, if Wi-Fi is unsuitable.
- A small web status page showing command result and last action.
- Feedback polling from the displays rather than showing only the last requested state.
- Watchdog and startup-safe behaviour.
- Enclosure, labelled buttons, fused power supply, and a documented reset procedure.
