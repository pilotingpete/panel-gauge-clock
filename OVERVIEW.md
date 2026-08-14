# Panel Gauge Clock — Codebase Overview

A clock that displays hours and minutes on two analog panel meters (voltmeter-style gauges) instead
of a screen. An Infineon XMC1302 microcontroller drives each gauge needle by PDM-dimming an LED
(the BCCU generates a one-bit sigma-delta bitstream per channel, not a PWM waveform) through a BCCU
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
invokes `$(TOOLCHAIN_ROOT)/bin/arm-none-eabi-gcc` — **see [Known issues](#known-issues--real-bugs) #2,
`TOOLCHAIN_ROOT` currently needs to be set manually** (edit `Build/makefile` or
`make TOOLCHAIN_ROOT=/path/to/gcc-arm-none-eabi` on the command line) before this will link.

### Flashing

On the XMC1300 boot kit dev board, flash `Build/Bin/panel_gauge_clock.hex` with **JFlashLite** (Segger
J-Link), or run `make flash` from `Build/` to do it from the command line via `JLinkExe`/J-Link
Commander (builds the `.hex` first if needed). `make flash` assumes `JLinkExe` is on `PATH` and uses
`JLINK_DEVICE=XMC1302-T038x0032` by default — a best guess derived from the compiler's
`XMC1302_T038x0032` define, **not yet verified against real hardware**; override it (and
`JLINK_IF`/`JLINK_SPEED`/`JLINK`) on the command line if J-Link doesn't recognize that device name.

**After flashing, if the hour gauge looks pegged/stuck** (observed via `make flash` in one session;
not yet checked against JFlashLite), **physically power-cycle the board** (unplug/replug whatever
supplies it, not just a button-reset) — this cleared it in under a minute when a plain wait of over a
minute did not, and code changes (pushbutton GPIO config, hour-count interpolation math — see
[Known issues](#known-issues--real-bugs) #1 and #5 below) made no difference to the symptom either.
The working theory is that flashing over SWD halts the CPU for programming, and
whatever's downstream of the BCCU's PDM output driving the actual meter movement (current source /
filter stage) can get left in a state that a normal MCU reset doesn't clear but a true
power-on-reset does. `make flash`'s J-Link `reset` command only resets the MCU core via the debug
port — it can't remove board power (and almost certainly isn't supplying it in the first place on a
USB-powered dev kit), so this isn't something the flash script can fix; it's a manual step.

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

## Known issues / real bugs

Originally found via code review; items 2-4 and 6 below have since been fixed (each in its own
commit). Item numbers are stable IDs matching the original list, not a strict ordering. Items 1, 5,
7, 8, 9 are still open — #1 and #5 specifically should not be re-attempted without hardware-in-loop
verification; see their entries for why (both had fixes flashed and reverted while chasing a
symptom that turned out to be an unrelated flash/power-cycle artifact, see [Flashing](#flashing)).

### Fixed

2. ~~`Build/makefile` has an empty `TOOLCHAIN_ROOT`~~ — fixed in `4f8b682`.
   [Build/makefile:41](Build/makefile#L41). Commit `2abc2cb` ("Update toolchain location for ubuntu")
   blanked out the old hardcoded macOS Homebrew path but never substituted a real one, so every
   compiler invocation became `"" + "/bin/arm-none-eabi-gcc"` → `/bin/arm-none-eabi-gcc`. Now
   auto-detected from `arm-none-eabi-gcc` on `PATH` via `command -v`, which works on both platforms
   without hardcoding either one; `make TOOLCHAIN_ROOT=...` still overrides it.

3. ~~`FeatGaugeDisplay_Init()` unconditionally resets the time to 12:30 on every boot~~ — fixed in
   `f9e1c42`. `FeatRTC_SetTime( 12, 30 );` ran every time the MCU started, regardless of whether the
   battery-backed RTC already had a valid time. `FeatRTC_Init()` now records whether the RTC was
   already running (`XMC_RTC_IsRunning()`, checked before it gets started) via
   `FeatRTC_WasRunning()`, and the 12:30 seed only fires on a genuine cold start.

4. ~~Unsigned rollover in the RTC log throttle~~ — fixed in `1008ec2`.
   [feat_rtc.c:36](Source/Feat/feat_rtc.c#L36): `if( now.seconds - old_sec >= 5 )` subtracted two
   unsigned values; when `seconds` rolled from 59 back to 0-4 the subtraction wrapped to a huge
   unsigned number that's always `>= 5`, firing the "log every 5 s" throttle on every scheduler tick
   around each minute boundary. Now computed as an explicit wraparound-safe value modulo 60.

6. ~~`FeatUART_PrintLine` scans for a literal `0x0A` byte instead of NUL-terminating~~ — fixed in
   `a38072f`. [feat_uart.c:47-59](Source/Feat/feat_uart.c#L47-L59) only worked because the `LOG()`
   macro always appends `"\n"` to its buffer; a direct caller passing an ordinary NUL-terminated
   string with no trailing `\n` would have walked off the end of the buffer looking for `0x0A`. Now
   iterates until `'\0'` (still bounded at 255 bytes).

### Still open

1. **Pushbuttons are configured as GPIO *outputs*, not inputs — DO NOT edit without
   hardware-in-loop verification.**
   [feat_pushbutton.c:21-23](Source/Feat/feat_pushbutton.c#L21-L23) sets INCR/DECR/ENTER
   (`P2.0`/`P2.1`/`P2.2`) to `XMC_GPIO_MODE_OUTPUT_PUSH_PULL` with `output_level = HIGH`, then
   `FeatPushbutton_Proc` calls `XMC_GPIO_GetInput()` on them expecting to read an external switch.
   The schematic shows each button (SW1/SW2/SW3) has its own switch-to-GND network with two 22 kΩ
   series resistors + a 1 µF debounce cap + a BAT760 Schottky clamp diode, which reads like a
   pulled-up-input topology, not something meant to fight an actively-driven push-pull output — so
   this still looks wrong from static analysis, and hasn't been re-tested since the revert below.
   Commit `3026468` changed this to `XMC_GPIO_MODE_INPUT_INVERTED_PULL_UP` and was briefly suspected
   of causing a pegged-hour-gauge symptom seen during this session, but that symptom has since been
   traced to something else entirely (a flash/power-cycle artifact — see [Flashing](#flashing)),
   unrelated to this pin config either way. `3026468` was reverted (`47204f6`) anyway, since it was
   never verified against real hardware and the investigation didn't get far enough to trust it
   before the actual cause was found. Restores the original output-mode configuration - not
   confirmed correct, just confirmed to be the known-working baseline the user had before this
   session. Still worth fixing properly at some point, just not blindly.

5. **Possible unsigned underflow in the hour sub-count interpolation — DO NOT edit without
   hardware-in-loop verification.**
   [feat_gauge_display.c:193](Source/Feat/feat_gauge_display.c#L193):
   `(hh_min_counts - hh_max_counts) / 12`, where both are `uint16_t`. In isolation this looks like it
   only produces the intended result if `hh_min_counts > hh_max_counts`, and nothing in the
   calibration flow enforces that ordering.
   **However**, this was never actually confirmed broken on real hardware — it was flagged from
   static code review alone. Three different attempts at "fixing" it this session (`601e823`,
   `3258fd9`, `d4c5dfa` — swapping the interpolation shape, then trying signed 32-bit math) were each
   flashed while chasing a pegged-hour-gauge symptom that, at the time, looked like it was tracking
   these changes. All three were reverted (`e035219` restores this function to be byte-for-byte
   identical to baseline commit `bdd718d`) when reverting *this* line specifically made no difference
   to the symptom — which was the first solid evidence that the peg was never actually caused by this
   code at all. It was later traced to a flash/power-cycle artifact unrelated to any firmware logic
   (see [Flashing](#flashing)): the board needs a physical power cycle after flashing, independent of
   what the firmware does. So the three reverted attempts here were most likely reverting non-bugs,
   not undoing real regressions - but since none of them were ever confirmed correct on hardware
   either, and calibration-direction-dependent integer math is exactly the kind of thing that's easy
   to get subtly wrong from reading code alone, this stays flagged as "don't touch blind." If
   revisited, do it with the board connected and the UART debug log open (logs
   `hh_max_counts`/`hh_min_counts` at boot), and remember to power-cycle after each flash before
   judging whether a change worked.

7. **Generated dependency filenames don't match their build rule** —
   [Build/Feat/subdir.mk](Build/Feat/subdir.mk): `C_DEPS` lists
   `.Feat/feat_feat_gauge_display.d`, `.Feat/feat_feat_logger.d`, `.Feat/feat_feat_pushbutton.d` (note
   the doubled `feat_` and the `.Feat/` vs `Feat/` directory), while the actual compile rule emits
   `Feat/<name>.d`. Doesn't break a clean build, but header-change detection for incremental rebuilds
   of those three files is unreliable — `make` after only touching a header may not recompile them.
   Not fixed yet: this is Eclipse-CDT-generated output, so a hand patch risks being silently
   overwritten/re-diverging the next time the project is regenerated from the IDE.

8. **Watchdog timeout is empirically tuned, not calculated** —
   [feat_wdt.c:9](Source/Feat/feat_wdt.c#L9): `window_upper_bound = 100000u, /* Units? Empirically
   this works out to ~3s. */`. For a safety-relevant timeout this is worth nailing down analytically
   from the datasheet (prescaler/clock) rather than trusting an empirical measurement that could shift
   with clock-source variation between boards. Not fixed yet: needs the WDT prescaler/clock math
   pulled from the datasheet, not just a code change.

9. **`transition()` busy-waits the whole scheduler while a calibration button is held** —
   [feat_gauge_display.c:280-292](Source/Feat/feat_gauge_display.c#L280-L292) spins in a `while`
   loop (servicing only the watchdog) until ENTER is released. Every other task — LED heartbeat, UART
   log, RTC read — is frozen for however long the operator holds the button. Low-impact since it's
   calibration-only and bounded by human reaction time, but it breaks the cooperative-scheduler model
   the rest of the firmware relies on. Not fixed yet: a real fix is a design change (make calibration
   advance non-blocking) rather than a small patch, and it's low severity.

## Improvement ideas

- **Power-supply monitor is unimplemented.** The hardware readme describes `P2.6 → ACMP/VADC` for
  input over/under-voltage detection with an open question about interrupt behavior, but there's no
  ACMP/VADC code anywhere in `Source/` — the feature exists on the PCB but not in firmware.
- **No sleep/low-power mode**, despite the readme budgeting 2-6 mA sleep current against a 50 mA
  battery-backup budget. The MCU currently just spins the scheduler continuously.
- ~~No command-line flashing path~~ — added `make flash` (`Build/makefile`), scripting `JLinkExe`/
  J-Link Commander. `JLINK_DEVICE` is a best-guess default, not yet verified against real hardware —
  see [Flashing](#flashing).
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
