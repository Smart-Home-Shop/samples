# WS2812 Snowflake samples

Three ways to drive the 103-LED snowflake from a Seeed XIAO ESP32-S3:

- **Standalone firmware** (`platformio/`): four winter effects that cycle every 15 seconds with
  a crossfade; press the BOOT button to skip to the next one. No Wi-Fi.
- **ESPHome** (`esphome/snowflake.yaml`): a Home Assistant light with colour, brightness and effects.
- **WLED** (`wled/ledmap.json`): an LED map so WLED's 2D effects follow the flake's shape.

There is also a 3D-printable desk stand in `stand/`.

The standalone firmware also runs on the **Snowflake C3**, the version of the flake with an ESP32-C3
on its back and its own USB-C socket: see [Snowflake C3 board](#snowflake-c3-board).

## Wiring

| Snowflake | XIAO ESP32-S3 |
|-----------|---------------|
| 5V        | 5V            |
| GND       | GND           |
| DIN       | D4            |

## Standalone firmware

Install [PlatformIO](https://platformio.org/), plug the XIAO in over USB, then from `platformio/`:

    pio run -t upload

### Making your own effect

An effect is a function in `platformio/src/main.cpp` that returns the colour of one LED at a given time. Use
`radius(led)` and `angle(led)` to place it on the flake, then add the function to `EFFECTS`.

`BRIGHTNESS` is kept low so the flake can run from USB. Raise it only with a supply to match.

## Snowflake C3 board

The Snowflake C3 needs no XIAO and no wiring: plug a USB-C cable into the socket at the top of the
flake, then from `platformio/`:

    pio run -e snowflake-c3 -t upload

If the upload cannot connect (a brand-new board's chip is blank and keeps resetting), hold BOOT, tap
RST, release BOOT, and run the upload again.

On this board the LEDs stay dark until firmware turns on the switch that powers them from USB and
enables the LED data line. `src/board_c3.h` does both, and prints a status line over the USB serial
port every 2 seconds (`pio device monitor`). Use it as the starting point for your own C3 firmware.

The same brightness limit applies: a computer's USB port supplies only 0.5 A. A 5 V supply on the
5V/GND pads also works; use either USB power or the pads, not both at once.

The ESPHome and WLED samples are written for the XIAO and do not yet set up the C3 board.

## ESPHome

Copy `esphome/secrets.yaml.example` to `esphome/secrets.yaml`, fill in your Wi-Fi details, plug
the XIAO in over USB, then:

    esphome run esphome/snowflake.yaml

The flake then appears in Home Assistant, and at <http://snowflake.local>, with brightness, colour,
an effect selector, a "next effect" button and an auto-cycle switch.

The custom effects (Ripple, Pinwheel, Frost) use the same LED positions as the standalone firmware.
ESPHome has no dithering, so very dim, slow fades are not as smooth as in the standalone firmware.

## WLED

1. Install WLED on the XIAO from <https://install.wled.me>.
2. In *Config > LED Preferences* set WS281x, colour order GRB, length 103, GPIO 5, and a current
   limit that suits your supply (500 mA for USB).
3. Upload `wled/ledmap.json` at `http://<address>/edit` and reboot.

If the `WLED-AP` hotspot never appears, the XIAO's radio is being driven too hard: lower
*Config > WiFi Setup > TX power* to 8.5 dBm.

The map places the LEDs on a 21 x 21 grid (about 4 mm per cell), which is what lets 2D effects
such as ripples and plasma follow the flake's real shape.

Expect some flicker when the LEDs are off or dim. The flake's WS2812C-2020 LEDs need shorter
pulses than standard WS2812 timing, and WLED has no setting for that; the standalone firmware and
the ESPHome config both set the timing explicitly.

## Desk stand

`stand/` has the two parts of a desk stand that holds the flake leaning back slightly, with the XIAO
hidden in the base:

- `snowflake-stand-base.stl`: the flake's bottom point drops into the cradle. A small sprung nub clicks
  into the bottom mount hole to hold it. To remove the flake, pull it straight up. The XIAO snaps into
  the pocket behind the cradle, with its USB-C port facing out of the back.
- `snowflake-stand-lid.stl`: snaps over the XIAO pocket. The three wires (5V, GND, DIN) run from the
  pads on the back of the flake through the notch in the lid.

Print both parts flat, as they are oriented in the files, in PLA or PETG. They need no supports.
