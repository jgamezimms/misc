# WS2812 matrix on XIAO nRF54L15

Standalone application for **upstream Zephyr v4.4.0**, targeting
`xiao_nrf54l15/nrf54l15/cpuapp`. The board definition is included in that Zephyr
release; no external board package or nRF Connect SDK is required.

## Animation

The 17 x 17 serpentine matrix displays the original decorated Christmas tree:

- A green tree with yellow highlights, red/blue decorations, a yellow star,
  a brown trunk and white ground is displayed.
- Snow falls over the image, advancing one row per update (100 ms by default).
- The white/green tree variant, year images and moving-pixel test remain
  commented out in `src/main.c` for reference. Advent candles were not present
  in the supplied source.

`MATRIX_ROWS`, `MATRIX_COLS`, the image arrays and the overlay's `chain-length`
describe the same fixed **289-pixel** matrix. A build assertion catches a
mismatch between the chain length and matrix dimensions. The current wiring
orientation is `E_UP_BOTTOM`.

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

The update period is configurable through
`CONFIG_SAMPLE_LED_UPDATE_DELAY` (milliseconds). Random numbers are only used
for decoration; `CONFIG_TEST_RANDOM_GENERATOR=y` retains the original app's
allowance for a non-cryptographic, timer-based generator.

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

## Scope

This import retains the original C source, including its inactive motifs, and
adds configuration for the XIAO nRF54L15. Unrelated sample board overlays and
editor caches from the original ZIP are not included. Other board targets have
not been ported here.

Build verification does not validate the electrical signal, LED timing, matrix
orientation or flashing on physical hardware.

## Verified build

- Zephyr: `v4.4.0` (`4f50f0ba8905f27b2f60123d0ee0934fda6fe134`).
- Board: `xiao_nrf54l15/nrf54l15/cpuapp`.
- Zephyr SDK: 1.0.1, Arm GNU compiler 14.3.0.
- A pristine build completed and generated `zephyr.elf` and `zephyr.hex`.
- Reported usage: 43,004 bytes flash and 16,048 bytes RAM.
- No compiler warnings. CMake emits the expected warning about the timer-based
  test random generator, which is used only for the snow effect.
- No hardware test or flashing has been performed.
