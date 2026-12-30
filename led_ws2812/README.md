# WS2812 matrix on XIAO nRF54L15

Standalone application for **upstream Zephyr v4.4.0**, targeting
`xiao_nrf54l15/nrf54l15/cpuapp`. The board definition is included in that Zephyr
release; no external board package or nRF Connect SDK is required.

## Design workflow

Open [tools/led_matrix_preview.html](tools/led_matrix_preview.html) locally.
No server, network or installation is required.

1. Choose a preset, edit pixels, create scrolling text or open a JSON design.
2. In **Design-Bibliothek**, click **Zephyr-App-Ordner öffnen** and select
   the `led_ws2812` application directory (not the repository root).
   Grant write permission when the browser asks. The studio scans `designs/`
   for JSON files. Select one and click **Design öffnen** to load it.
3. Enter a name, set the firmware LED brightness and optionally click
   **In Bibliothek speichern**. This saves an editable JSON file in
   `designs/` (existing files require confirmation before overwrite).
4. Click **Für Zephyr aktivieren**. This generates and writes
   `src/designs/custom.h` from the current design. Saving a library design
   and activating it are independent operations.
5. Run the normal build and flash commands below. No source or Kconfig
   editing is needed between designs.

The direct folder workflow uses the browser's File System Access API
(e.g. Chromium). Connect the folder again after reopening the page.
If folder access is unsupported or permission is denied, use the JSON and
C-header download buttons under **Export / Import**; copy the downloaded
`custom.h` to `src/designs/custom.h` manually. No config edits are needed.

The [design library](designs/) contains previous designs in the existing
JSON v2 frame format. JSON v1 static images remain importable. Most presets
export 40 frames at 100 ms each by default. Advent candles use 200 frames
at 100 ms. **Winter Breeze** uses 96 frames at 80 ms for a full 7.68-second
loop at 1× speed. **Fireworks 2027** (A2.4d) exports 500 frames at 60 ms
for a 30-second loop. Small bursts fade over 450 ms. Every 10 seconds a
local white flash precedes a large burst starting at a radius of two LEDs.
It expands for 750 ms, holds for 300 ms and fades over one second.
The seeded sequence keeps the preview and export in sync. You can adjust the frame count and duration in the
studio. Sampling starts at animation time zero. Scrolling text is
exported as one full cycle, including its selected background. All designs
loop. When saving or exporting, the speed control is baked into the frame
durations (rounded to milliseconds, minimum 20 ms); imported sequences
start at 1× speed. Text and animated presets are saved as frame sequences,
not as their original text/animation parameters.

The editor supports up to 512 frames to accommodate the existing 344-frame
Manami design. A frame consumes 867 bytes of RGB data plus 4 bytes for
duration, assuming a three-byte LED RGB structure. The 512-frame limit
therefore represents about 436 KiB of frame data before other firmware
overhead; actual usage is reported by the Zephyr build. Preview brightness
and diffuser settings do not affect exported data. **LED-Helligkeit
(Firmware)** controls the output scale and defaults to 25%; this is not
a calibrated current limiter. Actual timing is limited by the LED transfer
and scheduling. Preview motifs are not bit-identical to procedural firmware.

## Firmware and configuration

The checked-in `prj.conf` selects `CONFIG_LED_DESIGN_CUSTOM=y` by default.
The existing generic frame player reads `src/designs/custom.h`; the
checked-in header is the previous 120-frame custom sequence. The library
is not linked into firmware. Only the active header contributes frame data.
The main loop maps logical top-left row-major RGB to the physical serpentine
wiring and applies output brightness once.

| Symbol | Default | Description |
| --- | --- | --- |
| `CONFIG_LED_DESIGN_CUSTOM` | y | Generic frame sequence player. Leave selected for studio exports. |
| `CONFIG_LED_BRIGHTNESS_PERCENT` | 25 for custom, otherwise 100 | Legacy brightness fallback when the header has no brightness field; also used by procedural designs. |
| `CONFIG_LED_MATRIX_BOTTOM_FIRST` | y | Original bottom-left first row, serpentine. Set n for top-left first row. |
| `CONFIG_SAMPLE_LED_UPDATE_DELAY` | 125 for Feliz Navidad, otherwise 100 | Built-in frame period in ms (1–10000); custom sequences use their own durations. |
| `CONFIG_LED_ADVENT_CANDLES_COUNT` | 4 | Number of lit candles (1–4), only for the legacy Advent design. |

The old procedural C implementations and optional Kconfig design choices
(Christmas tree, Advent candles, Snowman, Star, Aurora, Fire, New Year,
Heart, and Feliz Navidad) are retained for manual development. Switching
to one of those legacy implementations requires changing the Kconfig
choice; this is not necessary for the new studio workflow. The legacy
Feliz Navidad renderer reconstructs 114 frames losslessly from a palette,
background, and text mask; the corresponding editable library sequence
has been reconstructed and checked against its original RGB checksum
`0x34708030`.

Hardware settings stay in Devicetree and Kconfig. `prj.conf` enables logging,
the SPI LED strip driver and the timer-based test random generator for
the legacy snow effect.

## Connections

| XIAO signal | Matrix connection |
| --- | --- |
| D10 / P2.02 / SPIM00 MOSI | DIN, through a suitable level shifter if required by the LEDs |
| GND | Matrix / external power supply ground |
| D8 / P2.01 / SCK | Leave unconnected; reserved by the SPI pinctrl |
| D9 / P2.04 / MISO | Leave unconnected; reserved by the SPI pinctrl |

Power the matrix from an external supply appropriate for its LEDs and current
draw, with a common ground. Do not power the 289 LEDs from the XIAO's 3.3 V rail.
Only MOSI carries data to the LEDs; there is no LED clock or chip-select wire.

The overlay preserves the original 4 MHz SPI encoding: eight SPI bits per LED
bit, `0x70` for one, `0x40` for zero, and GRB color order. These settings compiled
for the new board but still require a hardware check with the actual matrix.

## Build

Use a Zephyr workspace checked out at **v4.4.0**, its Python dependencies and
a compatible Zephyr SDK. The application resides outside the Zephyr source tree.
With `misc` next to `zephyr-workspace`, run from the workspace:

```sh
west build -p always -b xiao_nrf54l15/nrf54l15/cpuapp \
  ../misc/led_ws2812 -d ../misc/build/led_ws2812
```

Zephyr automatically loads
`boards/xiao_nrf54l15_nrf54l15_cpuapp.overlay`. No `BOARD_ROOT`, custom board
variant or Zephyr module is needed.

To create a separate workspace if needed, after installing west and the Zephyr
host prerequisites:

```sh
west init -m https://github.com/zephyrproject-rtos/zephyr --mr v4.4.0 zephyr-workspace
cd zephyr-workspace
west update
west zephyr-export
python -m pip install -r zephyr/scripts/requirements-base.txt
west sdk install --version 1.0.1 --gnu-toolchains arm-zephyr-eabi
```

Use the studio workflow above to activate a design before building.

## Flash and view logs

With the board connected over USB and an OpenOCD installation supporting
nRF54L15:

```sh
west flash -d ../misc/build/led_ws2812 --runner openocd
```

The board's onboard SAMD11 provides CMSIS-DAP and a USB serial port. Logs use
the board's default UART console at **115200 baud**. This board does not use
the XIAO nRF52840 UF2 copy procedure.

The firmware outputs are `build/led_ws2812/zephyr/zephyr.elf` and
`build/led_ws2812/zephyr/zephyr.hex` within the `misc` checkout.

## Scope and verification

This revision retains the existing overlay and legacy design implementations,
adds direct studio export and a repository-backed design library. Other boards
are not ported. Physical timing, electrical compatibility and actual
brightness/current draw require hardware verification. The new revision has
not been built with the Zephyr SDK in this environment.

The studio logic can be checked without a browser using Node.js:

```sh
node tools/tests/test_studio.cjs
```

The test uses mocked DOM and filesystem handles and verifies the library
round-trip, frame generation, brightness/period preservation, and separation
of save and activate. It does not exercise browser permission dialogs.

## Previous revision: verified build

- Zephyr: `v4.4.0` (`4f50f0ba8905f27b2f60123d0ee0934fda6fe134`).
- Board: `xiao_nrf54l15/nrf54l15/cpuapp`.
- Zephyr SDK: 1.0.1, Arm GNU compiler 14.3.0.
- A pristine build completed and generated `zephyr.elf` and `zephyr.hex`.
- Reported usage: 43,004 bytes flash and 16,048 bytes RAM.
- No compiler warnings. CMake emits the expected warning about the timer-based
  test random generator, which is used only for the snow effect.
- No hardware test or flashing has been performed.
