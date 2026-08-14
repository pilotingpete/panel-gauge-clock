# Panel Gauge Clock — Codebase Overview

A clock that displays hours and minutes on two analog panel meters (voltmeter-style gauges) instead
of a screen. An Infineon XMC1302 microcontroller drives each gauge needle by PDM-dimming an LED (the
BCCU generates a one-bit sigma-delta bitstream per channel, not a PWM waveform) through a BCCU
(Brightness/Color Control Unit) channel wired through a simple current-source / meter-movement
circuit — no stepper motors or servos. The project is a complete hobby-electronics product: custom
KiCad PCB, bare-metal C firmware, and datasheets, all in one repo.

- Firmware toolchain: `arm-none-eabi-gcc`, Cortex-M0, built via Infineon `XMCLib`/`CMSIS`.
- Hardware: KiCad project under [Hardware/panelGaugeClock/](Hardware/panelGaugeClock/).
- No RTOS — a hand-rolled cooperative round-robin scheduler drives everything from `main()`.

## Repository layout

| Path | Contents |
|---|---|
| [Source/App/](Source/App/) | `main.c`, the task scheduler, and the top-level application mode state machine |
| [Source/Feat/](Source/Feat/) | One "feature" module per subsystem (gauge display, RTC, NVM, pushbuttons, UART logger, LED, watchdog) |
| [Source/Libraries/](Source/Libraries/) | Vendored Infineon `XMCLib` peripheral drivers, `CMSIS` core headers, and Newlib syscall stubs |
| [Source/Startup/](Source/Startup/) | Reset vector table, startup assembly, `SystemInit` |
| [Build/](Build/) | Eclipse-style generated `make` project (`makefile` + per-directory `subdir.mk`) that actually compiles the firmware |
| [Hardware/panelGaugeClock/](Hardware/panelGaugeClock/) | KiCad schematic, PCB, footprints, gerbers, BOM |
| [Docs/Datasheeets/](Docs/Datasheeets/) | Vendor datasheets/app notes for the MCU and analog parts |
| [readme.md](readme.md) | Original design notes: current budget, pinout, calibration TODOs |

## Firmware architecture

`main()` ([Source/App/main.c](Source/App/main.c)) does a short LED-blink power-on delay, initializes
every `Feat*` module, then loops forever calling `AppScheduler_RunTasks()`.

**Scheduler** ([Source/App/app_scheduler.c](Source/App/app_scheduler.c)) is a static array of
`{ interval_ms, last_run_tick, function_ptr }` entries, declared with the `TASK_LIST__*` macros in
`main.c`. A 1 kHz `SysTick` ISR increments a tick counter; each pass through the main loop, any task
whose interval has elapsed is called with the elapsed `dt_ms`. Registered tasks:

| Task | Period | Purpose |
|---|---|---|
| `FeatPushbutton_Proc` | 5 ms | Debounce/hold detection for the 3 buttons |
| `AppMode_Proc` | 20 ms | RUN ⇄ CALIBRATE mode state machine |
| `FeatGaugeDisplay_Proc` | 100 ms | Compute needle positions, drive BCCU |
| `FeatRTC_Proc` | 1000 ms | Throttled UART time log |
| `FeatWDT_Service` | 1000 ms | Pet the watchdog |
| `FeatLED_BlipLED0` | 1500 ms | Heartbeat blink on the status LED |

**App modes** ([Source/App/app_mode.c](Source/App/app_mode.c)): `INIT → RUN`, then `RUN ⇄ CALIBRATE`.
Holding the ENTER button ≥3 s in RUN enters CALIBRATE; CALIBRATE returns to RUN once the calibration
state machine reports `CAL_OK`.

**Gauge display** ([Source/Feat/feat_gauge_display.c](Source/Feat/feat_gauge_display.c)) is the core
of the product:
- In RUN mode, reads the RTC, linearly interpolates hours/minutes into BCCU intensity "counts"
  (with a sub-count fractional term so the hour hand sweeps continuously instead of jumping once an
  hour), and pushes both channels with `XMC_BCCU_ConcurrentStartLinearWalk`.
- In CALIBRATE mode, walks a 6-state sequence (`MAX_HOURS → MIN_HOURS → MAX_MINUTES →
  MIN_MINUTES → SAVE_CAL → DONE`) so an operator can dial in the raw BCCU counts that correspond to
  each gauge's mechanical end-stops, using INCR/DECR to adjust and ENTER to advance. Results are
  persisted via `FeatNvm_*` + `FeatNvm_Commit()`.

**Other Feat modules**: `feat_rtc` wraps the XMC1300 hardware RTC (with a hand-tuned prescaler to
correct crystal drift) and converts 24h → 12h for display; `feat_nvm` stores calibration data in a
CRC-16-protected, primary/secondary redundant flash page pair (self-healing if one copy corrupts);
`feat_pushbutton` polls 3 GPIOs with software debounce + hold timing; `feat_uart` + `feat_logger`
provide a `printf`-style `LOG(level, fmt, ...)` macro out over UART; `feat_wdt` services the
independent watchdog; `feat_led` drives the status LED.

## Operating instructions

### Building

```sh
cd Build
make clean
make all
```

This produces `Build/Bin/panel_gauge_clock.{elf,hex}` plus a `.lst`/`.map`/size report. The makefile
invokes `$(TOOLCHAIN_ROOT)/bin/arm-none-eabi-gcc`, with `TOOLCHAIN_ROOT` auto-detected from
`arm-none-eabi-gcc` on `PATH`; override with `make TOOLCHAIN_ROOT=/path/to/gcc-arm-none-eabi` if the
toolchain isn't on `PATH`.

### Flashing

On the XMC1300 boot kit dev board, flash `Build/Bin/panel_gauge_clock.hex` with **JFlashLite** (Segger
J-Link), or run `make flash` from `Build/` to do it from the command line via `JLinkExe`/J-Link
Commander (builds the `.hex` first if needed). `JLINK_DEVICE` defaults to `XMC1302-T038x0032`;
override it (and `JLINK_IF`/`JLINK_SPEED`/`JLINK`) on the command line if J-Link doesn't recognize
that device name.

If the gauge display looks stuck after flashing, power-cycle the board (disconnect and reconnect its
power supply, not just a reset). Flashing over SWD halts the CPU for programming, which can leave the
analog gauge-driver stage (current source / filter downstream of the BCCU's PDM output) in a stale
state that a normal MCU reset doesn't clear but a full power-on-reset does.

### Serial console

USIC0 CH1 UART, 115200 8-N-1, on `P0.6` (TX) / `P0.7` (RX). Use a standard USB-serial cable
(red=+5V, black=GND, green=TXD, white=RXD — from [readme.md](readme.md)). All `LOG()` output goes
here; `Logger_Threshold` in [feat_logger.c](Source/Feat/feat_logger.c) is compiled at `DEBUG`, so
expect verbose output.

### Normal use

On power-up the clock boots into RUN mode and drives the gauges from the RTC. INCR/DECR (`P2.0`/`P2.1`)
nudge the time by ±1 minute per press or ±5 minutes while held (see `adjust_time()` in
`feat_gauge_display.c`).

### Calibration

Hold ENTER (`P2.2`) for ≥3 s in RUN mode to enter CALIBRATE. For each of the 4 steps (Max Hours → Min
Hours → Max Minutes → Min Minutes), hold INCR/DECR to sweep the raw BCCU count for that gauge's
end-stop up/down in steps of 5, then press ENTER to lock it in and advance. After the last step the
values are written to NVM and the clock returns to RUN.

## Known issues

### Fixed

- **`Build/makefile` had an empty `TOOLCHAIN_ROOT`**, breaking the build out of the box
  ([Build/makefile:41](Build/makefile#L41)). Now auto-detected from `arm-none-eabi-gcc` on `PATH`.

- **`FeatGaugeDisplay_Init()` unconditionally reset the time to 12:30 on every boot**, undermining
  the battery-backed RTC. `FeatRTC_Init()` now records whether the RTC was already running
  (`FeatRTC_WasRunning()`), and the 12:30 seed only fires on a genuine cold start.

- **Unsigned rollover in the RTC log throttle**
  ([feat_rtc.c](Source/Feat/feat_rtc.c)): the "log every 5 s" comparison subtracted two unsigned
  values and wrapped whenever `seconds` rolled past 0, firing on every scheduler tick around each
  minute boundary. Now computed as a wraparound-safe value modulo 60.

- **`FeatUART_PrintLine` scanned for a literal `0x0A` byte instead of NUL-terminating**
  ([feat_uart.c](Source/Feat/feat_uart.c)), relying on the `LOG()` macro always appending `"\n"`.
  Now iterates until `'\0'` (bounded at 255 bytes), correct for any C string.

### Open

- **Pushbuttons are configured as GPIO outputs, not inputs**
  ([feat_pushbutton.c:21-23](Source/Feat/feat_pushbutton.c#L21-L23)): INCR/DECR/ENTER are set to
  `XMC_GPIO_MODE_OUTPUT_PUSH_PULL`, and `FeatPushbutton_Proc` reads them with `XMC_GPIO_GetInput()`.
  The schematic's per-button debounce network (two 22 kΩ series resistors, a 1 µF cap, a Schottky
  clamp diode to GND) matches a pulled-up-input topology, not an actively-driven output. This is
  unresolved: it looks incorrect from the schematic and code alone, but has not been confirmed
  broken or fixed against real hardware.

- **Possible unsigned underflow in the hour sub-count interpolation**
  ([feat_gauge_display.c:193](Source/Feat/feat_gauge_display.c#L193)): `(hh_min_counts -
  hh_max_counts) / 12`, both `uint16_t`, only produces the intended result if `hh_min_counts >
  hh_max_counts`; nothing in the calibration flow enforces that ordering. Not confirmed to cause an
  actual problem on real hardware — flagged from code review, unverified.

- **Generated dependency filenames don't match their build rule**
  ([Build/Feat/subdir.mk](Build/Feat/subdir.mk)): `C_DEPS` lists `.Feat/feat_feat_gauge_display.d`,
  `.Feat/feat_feat_logger.d`, `.Feat/feat_feat_pushbutton.d` (doubled `feat_`, wrong directory),
  while the compile rule emits `Feat/<name>.d`. Doesn't break a clean build, but incremental
  header-change detection for those three files is unreliable. This is Eclipse-CDT-generated output,
  so a hand patch risks re-diverging the next time the project is regenerated from the IDE.

- **Watchdog timeout is empirically tuned, not calculated**
  ([feat_wdt.c:9](Source/Feat/feat_wdt.c#L9)): `window_upper_bound = 100000u` is commented "Units?
  Empirically this works out to ~3s." Worth deriving analytically from the datasheet
  (prescaler/clock) rather than trusting a measurement that could shift with clock-source variation
  between boards.

- **`transition()` busy-waits the whole scheduler while a calibration button is held**
  ([feat_gauge_display.c:280-292](Source/Feat/feat_gauge_display.c#L280-L292)): spins in a `while`
  loop (servicing only the watchdog) until ENTER is released, freezing every other task. Low-impact
  since it's calibration-only and bounded by human reaction time, but it breaks the
  cooperative-scheduler model the rest of the firmware relies on.

## Improvement ideas

- **Power-supply monitor is unimplemented.** The hardware readme describes `P2.6 → ACMP/VADC` for
  input over/under-voltage detection with an open question about interrupt behavior, but there's no
  ACMP/VADC code anywhere in `Source/` — the feature exists on the PCB but not in firmware.
- **No sleep/low-power mode**, despite the readme budgeting 2-6 mA sleep current against a 50 mA
  battery-backup budget. The MCU currently just spins the scheduler continuously.
- **Magic numbers scattered across modules** (debounce 30 ms, hold 3000 ms, calibration step ±5
  counts, calibration bounds 0-4095) aren't centralized, making them easy to drift out of sync if
  tuned in one place and not another.
- **No automated tests or CI** for the firmware logic (e.g. `linear_interp`, `adjust_counts`,
  `FeatRtc_AdjustTime`'s day-wraparound math) — these are pure integer math functions that would be
  cheap to unit-test off-target.
- **Vendored binaries in git** — datasheets (`Docs/Datasheeets/*.pdf`) and generated hardware
  artifacts (`gerber.zip`, cache files) are committed directly rather than referenced/ignored, which
  bloats repository size and history.
- **No firmware/hardware version stamping** — the PCB has a `hw-ver` footprint but firmware doesn't
  read or log a hardware revision, so a given `.hex` can't be traced back to which board rev it was
  built/calibrated for.
- **`readme.md` mixes hardware bring-up notes with build instructions**; now that this overview exists,
  consider splitting readme into hardware notes (as-is) and a slimmer top-level quickstart that points
  here.
