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

The CR88 is not being treated as the projector/display power controller. The
old project contains references to curtain relay functions, but on-site wiring
inspection confirms that the projection-screen motor is currently the only
physical load connected to the CR88. Those relay functions are separate from
the RS-232 power commands for the projector and NEC screens.

On-site wiring knowledge confirms that CR88 relays 1 and 2 are the two
projection-screen motor control outputs. The confirmed direction mapping is:

| Relay | Function |
|---:|---|
| 1 | Screen down |
| 2 | Screen up |

The relays close to energise the motor. The required pulse duration must follow
the existing manual-short procedure. Do not close both relays simultaneously.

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

On-site testing established that the projector uses NEC's binary PC-control
protocol, not the provisional printable `PWON`/`PWOFF` frame found in the
extracted project driver. It is connected through DA8 output 7 / TCP port
`2007`, using `9600 baud, 8 data bits, no parity, 1 stop bit`.

| Action | Byte sequence | Printable form |
|---|---|---|
| Power on | `02 00 00 00 00 02` | Binary NEC command |
| Power off | `02 01 00 00 00 03` | Binary NEC command |
| Select HDMI | `02 03 00 00 02 01 1A 22` | Binary NEC command |

The driver source constructs this as:

```text
STX + "PW" + state + "  " + ETX
```

Power ON, Power OFF, and HDMI selection were tested successfully through TCP
port 2007. The basic PH1400U PC-control set provides acknowledgements but no
simple read-only power-state query. The projector must be allowed to complete
its cooling cycle after OFF.

## NEC MultiSync X552S displays

The project extraction contains four NEC MultiSync X552S instances and an old
ASCII `ka` driver path. On-site testing has now confirmed that the installed
X552S uses NEC's binary external-control protocol instead. The serial settings
are `9600 baud, 8 data bits, no parity, 1 stop bit, no flow control`.

The confirmed power commands for monitor ID 1 are:

| Action | Command | Notes |
|---|---|---|
| Power on | `01 30 41 30 41 30 43 02 43 32 30 33 44 36 30 30 30 31 03 73 0D` | Confirmed on stage-right TV |
| Power off | `01 30 41 30 41 30 43 02 43 32 30 33 44 36 30 30 30 34 03 76 0D` | Confirmed on stage-right TV |
| Power/status query | `01 30 41 30 41 30 43 02 43 32 30 33 44 36 30 30 30 32 03 70 0D` | Confirmed response on stage-right TV |

The confirmed stage-right TV is connected to DA8 output 6 / TCP port 2006 and
responded to both power commands. The status response was a valid NEC binary
frame. Do not use the extracted `ka` strings for the live X552S control path
until another display proves that it accepts them.

## On-site DA8 output map

The DA8 at `10.0.1.25` is configured for Ethernet RS-232 insertion on all
eight outputs. PCS confirms the following direct mapping, all at `9600 8-N-1`:

| DA8 output | TCP port | On-site identification/status |
|---:|---:|---|
| 3 | 2003 | Balcony endpoint; active DTP signal observed |
| 4 | 2004 | Balcony endpoint; no active signal observed during test |
| 5 | 2005 | Probably stage-left TV; active DTP signal observed; binary response received |
| 6 | 2006 | Stage-right NEC X552S TV; power ON/OFF confirmed |
| 7 | 2007 | NEC NP-PH1400U projector; active DTP signal observed; HDMI and power commands confirmed |

Outputs 1, 2, and 8 showed no active display during the on-site test. Outputs
3, 5, 6, and 7 showed active DTP/HDCP status. The intermittent picture loss on
TV 6 is documented as a separate HDMI/HDCP endpoint fault, not a control-path
failure.

## What is still needed

The project extraction identifies the device models and driver commands, but the following must still be confirmed before wiring the ESP32 into live equipment:

- The physical identity and working serial path for the remaining active outputs.
- Whether the projector command needs a different serial framing or acknowledgement sequence.
- Whether the working route is through an Extron serial port, a network control port, or a distribution-unit RS-232 output.
- Whether the NEC projector requires a second confirmation command or a minimum delay between ON/OFF commands.

Do not connect an ESP32 UART directly to an RS-232 port. Use a suitable 3.3 V-to-RS-232 transceiver, and test with the system isolated from normal events.
