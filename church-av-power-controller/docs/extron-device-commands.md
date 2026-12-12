# Extron project command findings

Source: local Extron Global Configurator project `Chruch-as-built.gcplus`.

The project contains these relevant configured device types:

- NEC NP-PH1400U projector
- NEC MultiSync X552S displays, with four configured instances
- Extron DTP CrossPoint 84 IPCP SA
- Extron IPL Pro CR88 controller at `10.0.1.27`, used for projection-screen and curtain relays
- A named control-room screen/control endpoint at `10.0.1.28`

The LG Electronics 55LY330C entry appears to be an obsolete device retained in
the old Extron project. It is not included in the current controller scope.

## IPL Pro CR88 relay functions

The CR88 is not being treated as the projector/display power controller. Its
configured relay functions include projection-screen movement, with relay
labels such as `Screen Up` and `Screen Down`; the CR88 also controls the
curtains. Those are separate from the RS-232 power commands for the projector
and four NEC screens.

The ESP32 project should therefore keep two possible control groups separate:

1. **AV power:** NEC projector and four NEC X552S displays.
2. **Stage equipment:** projection screen and curtains, only if those relay
   functions are later brought into the new controller.

## Other Extron equipment identified on site

- **IPL Pro CR88 input 1** is understood to be associated with the fire system.
  This must be treated as a monitored safety input, not as a convenient ESP32
  trigger or power-control connection. The ESP32 must not be connected to it,
  inject signals into it, or alter its termination without formal approval and
  an appropriate interface.
- **IPL Pro S1** is understood to be associated with the building lighting.
  Lighting control is outside the initial AV power-controller scope and should
  remain electrically and logically separate.

## NEC NP-PH1400U projector

The embedded NEC driver uses a framed command with STX (`0x02`) and ETX (`0x03`):

| Action | Byte sequence | Printable form |
|---|---|---|
| Power on | `02 50 57 4F 4E 20 20 03` | `STX PWON__ ETX` |
| Power off | `02 50 57 4F 46 46 20 20 03` | `STX PWOFF__ ETX` |

The driver source constructs this as:

```text
STX + "PW" + state + "  " + ETX
```

The same driver includes a power query command, but the project does not expose a simple human-readable command table for every response path. The projector must be allowed to complete its cooling cycle after OFF.

## NEC MultiSync X552S displays

The project contains four NEC MultiSync X552S instances. The embedded NEC display driver uses the `ka` command family:

| Action | Command | Notes |
|---|---|---|
| Power on, individual display | `ka {device_id} 01\r` | Device ID must be confirmed for each display |
| Power off, individual display | `ka {device_id} 00\r` | |
| Query power | `ka {device_id} FF\r` | |

The driver documentation also shows the broadcast form `ka 00 01\r` for turning on all displays. The corresponding OFF command is expected to be `ka 00 00\r`, but this should be tested on one screen or against the manufacturer's protocol before deployment.

## What is still needed

The project extraction identifies the device models and driver commands, but the following must still be confirmed before wiring the ESP32 into live equipment:

- Which RS-232 port is assigned to each device or whether the Extron controller broadcasts the commands.
- The actual device IDs assigned to the four NEC screens and the LG screen.
- Serial settings: baud rate, parity, stop bits, and flow control.
- Whether the working route is through an Extron serial port, a network control port, or a distribution-unit RS-232 output.
- Whether the NEC projector requires a second confirmation command or a minimum delay between ON/OFF commands.

Do not connect an ESP32 UART directly to an RS-232 port. Use a suitable 3.3 V-to-RS-232 transceiver, and test with the system isolated from normal events.
