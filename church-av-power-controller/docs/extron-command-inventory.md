# Church AV Extron command inventory

Source reviewed: `Extron Source/Chruch-as-built.gcplus`.

This is an inventory of the configured device instances and the command families exposed by the embedded Extron drivers. A driver command being present does not, by itself, prove that the command is used by a particular button or event. The project stores some event/macro mappings as binary Global Configurator objects.

## Configured device instances

| Device | Configured driver/role | Current relevance |
|---|---|---|
| Extron DMP 128C AT at `10.0.1.23` | Audio processor | Audio routing, gain and mute; likely part of fire-alarm quieting |
| Extron DMP 128C AT at `10.0.1.24` | Second audio processor | Additional audio processing/routing unit |
| Extron DTP HD DA8 4K 330 | DTP distribution | Video distribution to the screens/projector |
| Extron DTP HDMI 4K 330 Rx ×5 | DTP receivers | HDMI and RS-232 delivery to the four displays/projector |
| Extron MPS 602 SA | Media presentation switcher/scaler | Current video input selection, replacing the failed CrossPoint in the live path |
| NEC NP-PH1400U | Projector | Current projector power control |
| NEC MultiSync X552S ×4 | Displays | Current screen power control |
| IPL Pro CR88 at `10.0.1.27` | IP control processor and relays | Projection screen, curtains, and fire-alarm input handling |
| TLP Pro 1020T at `10.0.1.26` | Touchpanel | User interface/control endpoint |
| Control Room Screen at `10.0.1.28` | Named control endpoint | Existing control-room interface |
| DTP CrossPoint 84 IPCP SA | Matrix switcher | Historical/installed matrix configuration; now reportedly bypassed |
| LG 55LY330C | Legacy display entry | Not part of the current system |

The DTP HD DA8 4K 330 is identified on the church LAN as `10.0.1.25`.

The remote receiver units are Extron DTP HDMI 4K 330 Rx devices. The project
uses their DTP links to carry HDMI and bidirectional RS-232 to the NEC
MultiSync X552S displays and NEC projector.

The current video source path uses an Extron MPS 602 SA in place of the failed
DTP CrossPoint. It should be treated as the live input switcher/scaler when
documenting the replacement control system.

## NEC NP-PH1400U projector

On-site testing established the live projector path as DA8 output 7 / TCP
port `2007`. The projector accepts NEC binary PC-control commands at the
installed `9600 8-N-1` serial setting. The originally extracted printable
`PWON`/`PWOFF` strings are not the working live protocol.

| Action | Bytes | Printable description |
|---|---|---|
| Power on | `02 00 00 00 00 02` | NEC binary command |
| Power off | `02 01 00 00 00 03` | NEC binary command |
| Select HDMI | `02 03 00 00 02 01 1A 22` | NEC binary command |

Power ON, Power OFF, and HDMI selection were tested successfully. The basic
PC-control set provides acknowledgements but no simple read-only power-state
query. The projector must not be hard-powered off during its cooling cycle.

## NEC MultiSync X552S displays

The original project extraction showed an ASCII `ka` command family, but live
testing has established that the installed X552S uses NEC's binary external
control protocol. Serial settings are `9600 8-N-1`.

| Action | Command |
|---|---|
| Power on, monitor ID 1 | `01 30 41 30 41 30 43 02 43 32 30 33 44 36 30 30 30 31 03 73 0D` |
| Power off, monitor ID 1 | `01 30 41 30 41 30 43 02 43 32 30 33 44 36 30 30 30 34 03 76 0D` |
| Power/status query, monitor ID 1 | `01 30 41 30 41 30 43 02 43 32 30 33 44 36 30 30 30 32 03 70 0D` |

The confirmed live endpoint is the stage-right TV:

```text
DA8 output 6 -> TCP port 2006 -> DTP receiver -> stage-right NEC X552S
```

Power OFF and ON were both tested successfully on that endpoint. The old `ka`
strings remain as historical project-driver findings only.

The individual X552S device IDs are not exposed as readable text by the binary project extraction and must be confirmed from the running controller or the device configuration.

## Extron DMP 128C AT audio processor

The DMP units are reachable on the church LAN at `10.0.1.23` and
`10.0.1.24`. Their login credentials were supplied separately and are
intentionally not stored in this repository.

The DMP driver exposes these relevant command families:

- Audio mute/unmute
- Program mute
- Output mute
- Mic mute and mic-mix mute
- Gain/attenuation
- Matrix and mixpoint control
- DTP output mute and level
- Status polling and response handling

The embedded DMP driver identifies audio mute values as:

```text
1Z    mute
0Z    unmute
Z     query/update audio mute
```

The project does not expose a plain-text event line proving whether fire input 1 invokes `1Z` directly, a program-mute command, an output-mute command, or a stored DMP preset. That mapping needs to be viewed in Global Configurator's Events/Macros or observed during a controlled fire-input test.

## Extron DTP HD DA8 4K 330

The official Extron documentation confirms that the DA8 accepts SIS control
over its LAN interface:

| Service | Protocol | Port | Function |
|---|---|---:|---|
| Telnet SIS | TCP | 23 | Plain SIS control |
| SSH SIS | TCP | 22023 | Secure SIS control |
| RS-232 insertion | TCP | 2001-2008 | Network-delivered serial data; output N maps to port 2000+N |

The likely replacement-control path is therefore:

```text
ESP32 → TCP SIS/RS-232 insertion → DTP HD DA8 4K 330
      → DTP output → DTP receiver
      → receiver RS-232 → NEC display/projector COM port
```

The DA8's Cat links are DTP transport links, not ordinary Ethernet links to
the receivers. The DA8's separate LAN port is the normal IP control path.

The configured distribution driver contains commands for:

- Input selection/ties
- Output selection
- DTP output mute and level
- DTP analogue output mute and level
- Post-matrix mute and level
- Matrix status queries

The project identifies the named routes `TV DTP`, `Projector DTP`, and `TV DTP - DA8 Output`. The current physical arrangement reportedly bypasses the failed CrossPoint matrix, so these commands should be treated as configuration inventory rather than assumed live operations.

On-site testing confirmed the DA8 login, SIS operation, and Ethernet insertion
configuration. PCS shows all eight outputs set to Ethernet insertion at 9600
baud, 8-N-1. The stage-right TV on output 6 was controlled successfully via
TCP port 2006.

## IPL Pro CR88

The old project contains relay functions including:

- `Screen Up`
- `Screen Down`
- Relay 1 through Relay 8
- Relay pulse/state/toggle functions

On-site wiring confirms that the projection-screen motor is the only physical
load currently connected to the CR88. Relays 1 and 2 feed that motor:

```text
Relay 1 = screen down
Relay 2 = screen up
```

The relays close to energise the motor. The two motor relays must never be
closed together, and the existing manual-short pulse duration should be used.

The CR88 also has the fire-alarm-related input path. Input 1 is understood to be a contact from the fire alarm into the AV system. Its expected purpose is to cause the AV system to become quiet, not to control the fire alarm.

The exact input-1 event chain is not readable as a simple text command in the extracted project. It may be implemented as a GVE event, macro, command-instance logic, or stored DMP action.

The CR88 is reachable on the church LAN at `10.0.1.27`. Login credentials
were supplied separately and are intentionally not stored in this repository.

## DTP CrossPoint 84 IPCP SA

The driver contains matrix tie commands, including audio/video tie selection, output-all handling, DTP output level/mute, analogue output level/mute, post-matrix level/mute, and status polling. Since the CrossPoint is now out of circuit, these commands should not be included in the first ESP32 implementation.

## IPL Pro S1 and lighting

The IPL Pro S1 is reportedly associated with the lighting system. No lighting commands should be reproduced in the AV power controller until its exact role, inputs, outputs, and command protocol are separately confirmed.

## Commands suitable for the first ESP32 prototype

The initial test firmware should therefore target only:

1. NEC projector binary ON/OFF commands.
2. NEC X552S ON/OFF commands, once device IDs are confirmed.
3. Optional audio mute/unmute only after the fire-alarm event behaviour has been documented and an approved isolated interface is defined.

It should not attempt to control the CR88 fire input, the IPL Pro S1, the lighting, or the obsolete CrossPoint matrix.
