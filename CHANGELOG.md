# Changelog

All notable changes to this repository are listed here. Versions follow [Semantic Versioning](https://semver.org/).
Entries under **Breaking** need source changes in code that used the affected API; any of them calls for a major
version bump (a minor bump before 1.0).

## [Unreleased]

### Breaking

- A `GpioSet()`, `GpioRead()` or `Log()` hook with the wrong parameters is a compile error. It was taken for a
  missing hook and never called. A port with such a member under a hook's name must correct its signature or rename
  it.

### Added

- Tests of the register and table values, limits and edges. Mutation testing is now a check of the CI gate at
  the standard level (80 % kill rate); mutants that cannot change behaviour are listed with their reason in
  `_config/mutation-equivalents.yml`.
- `SetSpiWatchdog(enable, reload)` turns the SPI watchdog on or off and sets its timeout in Config Mode without a
  full `ApplyConfig()` (section 5.2.2): WD_RELOAD first when enabling, SPI_WD_EN read back, nothing else written;
  Mission Mode returns `WrongState`.
- Declares its hardware level in `driver.yml` (`hardware.level: H0`, host model only) and in the README badge; nothing
  in this driver is verified on a chip.

### Changed

- The ESP32 examples build with espidf-tools v1.1.0, which takes ESP-IDF v5.5.7 (Mbed TLS 3.6.8 security fixes) instead
  of the moving `release/v5.5`; the CI container has the same commit.
- **plan-driver skill: the driver stands on its own.** The plan no longer surveys kb-core or proposes
  concepts to it; section 5 lists what the driver asks of its own port and board instead.
- The repository moved to kokeb-labs-drivers; URLs follow.
- Hardware page: the pinout, the block diagram and the application circuit are now figures drawn from
  `docs/hardware.yml`, which also generates the pin table (replacing the hand-written one) and the parts table.
  Every pin, block and part cites the datasheet section and page; values the datasheet does not give are marked as
  not confirmed. `kokeb-docs hardware --kicad-netlist` exports the circuit.
- Synced with the driver template: `tools/preflight.sh` runs clang-tidy over every file CI lints, as CI does, and
  the hardware-lessons review adds the switch-off, channel-in-doubt and fuzz-skip lessons.
- Takes driver-template #45: `tools/preflight.sh --container` also runs the ESP32 example builds and the MISRA scan, and
  the host tests accept the GCC 10 floor.
- Builds and passes its tests with the declared compiler floor, GCC 10 and Clang 13 (`language.compilers`), as the
  weekly floor job checks.
- The `_u8`, `_u16` and `_u32` literal operators are `constexpr` instead of `consteval` on Clang 13 (Clang 13 leaves a
  consteval call in a template member unevaluated and then fails to link); a literal that does not fit is still a
  compile error where it is a constant expression, and traps where it is not. Other compilers are unchanged.

## [0.1.0] - 2026-11-09

### Added

- **Driver**: the first version of the Infineon TLE92466ED driver (datasheet Rev. 1.2): start-up with the RESN
  pulse or t_POR, INIT_DONE, the ICVID identity and the start-up faults reported and cleared; Config and Mission
  Mode; per-channel mode, current setpoint, integrating current controller, PWM frequency controller, dither, slew
  rate and diagnosis; parallel pairs; channel enables written from a fresh read of CH_CTRL; feedback under the
  freeze of section 4.10.5; supply and temperature readings; every diagnosis register, a fault latch and the clears;
  the OFF-state overcurrent check; the self-test; the SPI watchdog; the external clock; raw register reads.
- **Protocol**: 32-bit frames with CRC-8 SAE J1850 and a two-frame access with an anchor read that checks every
  reply (CRC, width, R/W echo, status, stuck and looped-back lines, repeated words), bounded retries of reads,
  resynchronisation after a failure, reset detection.
- **Safe switch-off**: a disable writes even when the CH_CTRL read fails, `EnterConfigMode()` and a refused
  `EnterMissionMode()` drive EN low whatever happens on the bus, and `GetDroppedChannels()` reports the channels the
  chip switched off on its own, from validated reads only. The CH_CTRL copy never reports a channel on that is off,
  whether a write's reply carries the register before or after the write (section 5.2.1); the host tests run under
  both readings. A write whose reply failed may have taken effect: every copy the driver decides on without I/O
  then holds the more dangerous value or is unknown, and a guard on an unknown value returns `WrongState` with
  nothing sent (`docs/contract.md`, "Ambiguous writes").
- **Release gate**: bench step 1 of `docs/limitations.md` (how the chip clears its flags) must pass before a
  final release; until then the driver is released only as a release candidate.
- **Port**: `SpiInterface` and the `SpiPort` concept with exact-signature hooks; optional `GpioSet()`, `GpioRead()`
  and `Log()`; the bus requirements as `constexpr`.
- **Tests and examples**: a chip model written from the datasheet, host tests of every operation and failure path,
  compile-fail tests, documentation snippets, a fuzz target with its corpus, the host example and the ESP32
  example.
