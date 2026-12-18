# Design library

Editable LED Matrix Studio JSON files, independent of the firmware. Open
`../tools/led_matrix_preview.html`, connect the `led_ws2812` application
directory, then select/open a design. Save changes as a new name or overwrite
the existing file after confirmation.

- `custom.json`: the previous `src/designs/custom.h` (120 frames).
- `manami.json`: the previous `custom_manami.h` (344 frames).
- `parade.json`: the previous `custom_parade.h` (102 frames).
- `blue_pixel.json`: the one-pixel legacy example.
- `feliz_navidad.json`: the original snowman and scrolling-text frame sequence
  reconstructed from `src/designs/feliz_navidad.c`.

All use the existing v2 format: 17 × 17 logical RGB, top-left row-major,
one duration in milliseconds per frame, and an optional `brightness_percent`
(1–100, default 25). Legacy v1 single images remain importable. Frame data is
stored before output brightness scaling. The editor supports 1–512 frames,
20–60000 ms per frame, and looping playback.

The library does not affect the firmware until **Für Zephyr aktivieren** is
clicked. This writes only `src/designs/custom.h`. The library stores a
frame sequence, not editable procedural or text-layer parameters.
