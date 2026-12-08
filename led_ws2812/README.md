# WS2812 matrix on XIAO nRF54L15

Standalone application for **upstream Zephyr v4.4.0**, targeting
`xiao_nrf54l15/nrf54l15/cpuapp`. The board definition is included in that Zephyr
release; no external board package or nRF Connect SDK is required.

## Designs and configuration

Select exactly one design in `prj.conf` (or use `west build -t menuconfig`).
Remove the previous design assignment when changing the selection.

| Kconfig symbol | Design |
| --- | --- |
| `CONFIG_LED_DESIGN_CHRISTMAS_TREE=y` | Christmas tree (Kconfig default; original tree and snow) |
| `CONFIG_LED_DESIGN_ADVENT_CANDLES=y` | Advent candles |
| `CONFIG_LED_DESIGN_SNOWMAN=y` | Snowman |
| `CONFIG_LED_DESIGN_STAR=y` | Star |
| `CONFIG_LED_DESIGN_AURORA=y` | Aurora |
| `CONFIG_LED_DESIGN_FIRE=y` | Fire |
| `CONFIG_LED_DESIGN_NEW_YEAR=y` | New year 2027 |
| `CONFIG_LED_DESIGN_HEART=y` | Heart |
| `CONFIG_LED_DESIGN_FELIZ_NAVIDAD=y` | Snowman with green Feliz Navidad (selected in prj.conf) |
| `CONFIG_LED_DESIGN_CUSTOM=y` | Custom frame sequence |

All application-specific settings:

| Symbol | Default | Description |
| --- | --- | --- |
| `CONFIG_SAMPLE_LED_UPDATE_DELAY` | 125 for Feliz Navidad, otherwise 100 | Built-in frame period in ms (1–10000); custom sequences use their own durations. The SPI transfer imposes a practical lower bound. |
| `CONFIG_LED_BRIGHTNESS_PERCENT` | 100; 25 for custom | Output RGB scale (1–100); not a current limiter. Built-in patterns already use reduced RGB values. |
| `CONFIG_LED_MATRIX_BOTTOM_FIRST` | y | Original bottom-left first row, serpentine. Set n for top-left first row. |
| `CONFIG_LED_ADVENT_CANDLES_COUNT` | 4 | Number of lit candles (1–4), only for the Advent design. |

Other settings explicitly present in `prj.conf`:

| Symbol | Value | Purpose |
| --- | --- | --- |
| `CONFIG_LOG` | y | Enable logging. |
| `CONFIG_LOG_DEFAULT_LEVEL` | 3 | INFO logging. |
| `CONFIG_LED_STRIP` | y | Enable LED strip subsystem. |
| `CONFIG_WS2812_STRIP_SPI` | y | WS2812 SPI driver. |
| `CONFIG_SPI` | y | SPI subsystem. |
| `CONFIG_TEST_RANDOM_GENERATOR` | y | Non-cryptographic random source for decorative snow. |

Example: to use Advent candles, replace the design line in `prj.conf` with:

```ini
CONFIG_LED_DESIGN_ADVENT_CANDLES=y
CONFIG_LED_ADVENT_CANDLES_COUNT=2
CONFIG_SAMPLE_LED_UPDATE_DELAY=100
```

The matrix has 289 pixels. Each design implements `design_render()`, returning
the requested frame period in milliseconds. CMake builds only the selected
design implementation; the main loop handles the physical mapping, brightness
and SPI transmission. New built-in motifs are procedural approximations of the
browser previews; the original Christmas tree is retained from the existing firmware.

## Feliz Navidad

The current `prj.conf` selects `CONFIG_LED_DESIGN_FELIZ_NAVIDAD=y`.
The original LED Matrix Studio export contains 114 frames (17 x 17 RGB),
125 ms each, giving a 14.25-second loop. The text moves left by one pixel
per frame (8 pixels/s) behind the fixed snowman. Its original RGB is
(30, 237, 2). The image already includes the studio's background scaling.

`src/designs/feliz_navidad.c` reconstructs the exported frames from a 16-color
palette, the background image and an 87-column monochrome text mask.
These arrays use 511 bytes of logical data (plus the 3-byte text color)
instead of 98,838 raw RGB bytes. All reconstructed RGB values were checked
against the export; the concatenated row-major frames have FNV-1a32
`0x34708030`. The masked text is specific to this exported design and is not
a general font renderer.

Use `CONFIG_SAMPLE_LED_UPDATE_DELAY=125` for the original speed (default for
this design). `CONFIG_LED_BRIGHTNESS_PERCENT` defaults to 100 for this design,
meaning no additional scaling of the exported RGB values. Start at a lower
value (e.g. 25) if required by the external power supply, then increase as
appropriate. The studio's preview brightness and diffuser are not encoded in
the export. The actual LED appearance and timing still need hardware testing.

## Offline design studio

Open [tools/led_matrix_preview.html](tools/led_matrix_preview.html) locally
in a browser. No server, network or installation is required.

1. Choose a preset and **Frame bearbeiten**, or start with **Leeres Bild**.
   **Vorlage als Sequenz** samples a preset at a chosen frame count and period.
2. Paint pixels with the color picker, brush, eraser and undo.
3. In the frame editor, add an empty frame, duplicate, reorder or delete frames.
   Choose a frame in the dropdown and set its duration (20–60000 ms).
4. Play/pause the sequence; editing is disabled during playback.
5. Export JSON to keep an editable design; JSON v1 static images remain importable.
6. Export **C-Sequenz (custom.h)** and replace `src/designs/custom.h` with it.
7. Replace the active design in `prj.conf` with `CONFIG_LED_DESIGN_CUSTOM=y`.
   Rebuild and flash. The included custom header is a one-pixel example.

Exports use unscaled logical RGB in row-major, top-left order. Never reorder
them to physical LED order; the firmware maps them once. Preview brightness
and glow do not affect exported data. The custom firmware defaults to 25%
brightness; lower as needed for your supply. A frame consumes 867 bytes of RGB
data (plus a 4-byte duration), so 100 frames require about 85 KiB of flash
assuming the standard three-byte LED RGB structure. The editor caps sequences
at 256 frames. Playback loops; actual timing is limited by the LED transfer
and scheduling. Preview motifs are not bit-identical to procedural firmware.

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

See the configuration tables above for selecting and adjusting a design.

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

This revision keeps the existing overlay and the original Christmas tree with
snow, adds selectable designs, and introduces an offline editor for frame
sequences. The inactive motifs in the old main.c are available in the previous
Git revision. Other boards are not ported. Physical timing, electrical
compatibility and actual brightness/current draw require hardware verification.
The new revision has not been built with the Zephyr SDK in this environment.

## Previous revision: verified build

- Zephyr: `v4.4.0` (`4f50f0ba8905f27b2f60123d0ee0934fda6fe134`).
- Board: `xiao_nrf54l15/nrf54l15/cpuapp`.
- Zephyr SDK: 1.0.1, Arm GNU compiler 14.3.0.
- A pristine build completed and generated `zephyr.elf` and `zephyr.hex`.
- Reported usage: 43,004 bytes flash and 16,048 bytes RAM.
- No compiler warnings. CMake emits the expected warning about the timer-based
  test random generator, which is used only for the snow effect.
- No hardware test or flashing has been performed.
