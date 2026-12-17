# AGENTS.md

Bare-metal STM32F103C8T6 (Blue Pill) Ring-Con simulator project. No HAL/CMSIS/libc (`-nostdlib`, `-ffreestanding`). Targets Wokwi Blue Pill simulation (ADC1 basic conversion only; no DMA/PWR/RTC/IWDG in Wokwi).

## Commands

Host logic tests (CMake + CTest + GoogleTest; host configure only, no ARM toolchain needed):
```bash
cmake -B build_host -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build_host
ctest --test-dir build_host --output-on-failure
```
- Root `CMakeLists.txt` has two branches: `if(CMAKE_CROSSCOMPILING)` → `firmware.elf`; `else()` → `enable_testing()`, `add_subdirectory(tests)`. Project languages are `C CXX ASM`, C++20 globally (`CMAKE_CXX_STANDARD 20`, extensions off). The ARM toolchain file sets both `CMAKE_C_COMPILER arm-none-eabi-gcc` and `CMAKE_CXX_COMPILER arm-none-eabi-g++`.
- `tests/CMakeLists.txt` fetches GoogleTest v1.15.2 via `FetchContent` (URL zip, needs internet on first configure) and defines 1 plain-C test (`ssd1306`) plus five GoogleTest executables that link the real firmware logic sources: `test_ring_queue` (9 tests, header-only), `test_ring_input` (8 tests), `test_ring_rep` (5 tests), `test_ring_game` (8 tests), `test_ring_motion` (12 tests); individual tests discovered via `gtest_discover_tests` → 43 CTest cases total. Our targets compile with `-Wall -Wextra -Wpedantic -Werror` (C++ tests also `-Wconversion`).
- Manual `gcc` commands for individual tests still work but are not the primary path; `build_host/` and `build_arm/` are gitignored.
- `tests/test_ssd1306.c` stubs `i2c1_write()` (so `i2c1.c` is NOT linked there) and checks the framebuffer, font, `ssd1306_draw_int` and flush transaction layout on the host.
- `ring_motion` is host-tested without hardware deps (`mpu6050.c` has no host test, it is an I2C register driver). `test_ring_motion` includes `firmware/Core` and `firmware/Drivers` because `ring_motion.h` includes `mpu6050.h` for types/constants.
- CI: `.github/workflows/ci.yml` runs two jobs on push/PR: `host-tests` (Ubuntu, CMake+Ninja+CTest) and `arm-firmware` (downloads official ARM GNU Toolchain `13.2.rel1`, builds `build_arm/firmware.elf`).

Firmware build (requires `arm-none-eabi-gcc` + Ninja):
```bash
cmake -B build_arm -G Ninja "-DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi-toolchain.cmake"
cmake --build build_arm
```
Outputs `build_arm/firmware.elf`, `.bin`, `.hex`, `firmware.map`. `wokwi/wokwi.toml` points to `../build_arm/firmware.elf` — rebuild before starting Wokwi. If CMake complains the cache was created at a different path, delete `build_arm/` and reconfigure.

## Architecture

- `firmware/Core/ring_input.{h,hpp,cpp}`: pure platform-independent signal path: 8-sample moving average → signed `bend` (−1000..+1000) → `RingState` (`NEUTRAL`/`SQUEEZE`/`PULL`) with enter(300)/release(120) hysteresis. Struct exposes `filtered_raw`. Implemented in C++20 (`namespace ring`, `ring::Input` = `RingInput`, `ring::State` = `RingState`, `inline constexpr` constants, `input_init`/`input_update`/`state_name`), with `extern "C"` wrapper (`ring_input_init/update`, `ring_state_name`, null-checked) for `main.c`. Keep MCU headers out so host tests compile.
- `firmware/Core/ring_rep.{h,hpp,cpp}`: detects squeeze edges; returns `RING_EVENT_SQUEEZE_START/END`, counts completed reps and hold duration. Time math uses unsigned subtraction (wrap-safe). C++20 `ring::RepCounter`/`ring::Event`, `rep_init`/`rep_update`/`event_name`, plus `extern "C"` wrapper.
- `firmware/Core/ring_game.{h,hpp,cpp}`: "charge, attack, guard" game. Returns a `RingGameResult` struct (flags `attack`/`miss`/`guard`/`round_end`/`round_won`) so one update can report several things. C++20 `ring::Game`/`ring::GameResult`, `game_init`/`game_update`/`game_charge_percent`/`game_time_left_ms`, plus `extern "C"` wrapper. `game_init` assigns fields explicitly (aggregate zeroing could emit a `memset` call, unavailable with `-nostdlib`).
  - SQUEEZE: charge up to 1000 ms; release ≥300 ms → ATTACK worth `charge_ms / 100` points (3..10), shorter → MISS.
  - PULL: hold ≥300 ms then release → GUARD +2 points; shorter ignored.
  - Round: 30 s, target 30 points; round end resets score and increments level on win, tracks `best_score`. Call every sample to accumulate timers.
- `firmware/Core/ring_motion.{h,hpp,cpp}`: pure integer motion logic over `Mpu6050Sample`, now implemented in C++20 (`namespace ring`, `ring::Motion` = `RingMotion` from `ring_motion.h`, `inline constexpr` thresholds `kStrikeRaw`/`kReleaseRaw`/`kCooldownMs`/`kTiltMinSpan`; reference API `ring::motion_update`/`ring::motion_swing_dps`). `ring_motion.cpp` also exports the `extern "C"` wrapper (`ring_motion_init/update/swing_dps`, null-checked) that `main.c` calls unchanged. `ring_motion.h` and `mpu6050.h` have `extern "C"` guards for C++ inclusion. Algorithm unchanged: `tilt = ax*1000/(|ax|+|az|)` (-1000..+1000, skipped when `|ax|+|az| <= TILT_MIN_SPAN 400`, smoothed 3/4); `swing` = sum of `|gyro|` axes (raw LSB) smoothed 3/4, `motion_swing_dps()` divides by 131. Strike: raw sum ≥ `RING_MOTION_STRIKE_RAW` (150 °/s) while `shake == false` and outside 350 ms cooldown → increments `strikes`, returns true once; `shake` clears only at ≤ `RING_MOTION_RELEASE_RAW` (60 °/s) hysteresis. Not yet wired into `ring_game` scoring. Firmware compiles this TU with `arm-none-eabi-g++` and CXX-only flags `-fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -fno-unwind-tables -fno-asynchronous-unwind-tables` (via `$<COMPILE_LANGUAGE:CXX:...>`), still linked `-nostdlib` with no libstdc++ (verified: no `__cxa`/`_Unwind` symbols).
- `firmware/Core/ring_queue.hpp`: first C++20 module (header-only, namespace `ring`), fixed-capacity FIFO `template <typename T, std::size_t Capacity> class RingQueue` with `std::array<T, Capacity>` storage (no heap, T must be default-constructible), `constexpr`/`noexcept`/`[[nodiscard]]`. `push` returns false when full (no overwrite), `pop` returns `std::optional<T>`, `front` returns pointer or nullptr, plus `empty/full/size/capacity/clear`. Not used by firmware yet; host-tested via GoogleTest and not wired into CMake firmware sources (header-only).
- `firmware/Core/main.c`: ADC calibration (average 32 samples at startup), 20 ms sampling, 200 ms report (`tilt=.. swing=..dps str=..`), LED on while not neutral, prints state/rep/game/strike events over UART, refreshes OLED every 500 ms. Initializes OLED and MPU6050 independently (each failure reported, game continues); OLED rows 6/7 show `SWING <dps> ST <strikes>` (or `SWING - NO IMU`) and `ROUND <n> TILT <signed>`.
- `firmware/Drivers/stm32f103_hal_bare.{c,h}`: board init + `board_adc1_read()`, UART helpers with bounded waits, SysTick 1 ms, active-low LED PC13, `wfi`.
- `firmware/Drivers/i2c1.{c,h}`: register-level I2C1 on PB6 (SCL) / PB7 (SDA), standard mode 100 kHz, bounded waits; `i2c1_write`, `i2c1_write_reg`, `i2c1_read_regs`, `i2c1_probe`. Failures are classified via `i2c1_status()` (`BUSY`/`START`/`ADDR`/`DATA`/`RX`) with `i2c1_last_sr1()`/`i2c1_last_sr2()` snapshots; `main.c` prints them plus an I2C scan when the OLED does not answer.
- **I2C needs pull-ups:** PB6/PB7 are AF open-drain, and STM32F1 has no internal pull-ups in that mode, so `wokwi/diagram.json` has 4.7k resistors (`r_sda`, `r_scl`) from both lines to 3V3. Without them the bus floats and nothing ACKs.
- `firmware/Drivers/ssd1306.{c,h}`: SSD1306 128x64 at 0x3C, 128x64 framebuffer, 5x7 font (supports space..'Z'; lowercase is uppercased), `ssd1306_draw_text/uint/int`, `ssd1306_flush`. Full-screen flush is blocking (~90 ms at 100 kHz), which is why it runs every 500 ms, not per sample.
- `firmware/Drivers/mpu6050.{c,h}`: MPU6050 at 0x68 (`AD0`→GND; 0x69 if AD0→VCC). `mpu6050_init()` checks WHO_AM_I (`0x68`), wakes (`0x6B`=0), sets DLPF `0x1A`=0x03 and ±2 g / ±250 °/s (`MPU6050_ACCEL_LSB_PER_G 16384`, `MPU6050_GYRO_LSB_PER_DPS 131`). `mpu6050_read()` burst-reads 14 bytes from `0x3B` into `Mpu6050Sample`.
- Hardware mapping: slider `SIG` → `PA0` (ADC1_IN0), LED `PC13` active-low, USART1 TX `PA9` 115200 8N1 at 8 MHz HSI; OLED `SDA`→`PB7`, `SCL`→`PB6`, powered from 3V3; MPU6050 `SDA`→`PB7`, `SCL`→`PB6`, `AD0`→GND, powered from 3V3. Wokwi diagram slider initial value 512, placed left of the board; OLED and MPU6050 on the right. Wokwi MPU6050 values change only via attrs (`accelX/Y/Z` in g, `rotationX/Y/Z` in °/s) or automation `set-control`; `wokwi/shake.yaml` is a sample scenario (`wokwi-cli wokwi --scenario wokwi/shake.yaml`).
- `startup_stm32f103xb.s` + `linker.ld`: copied from SmartButtonController; Flash 64K @ 0x08000000, RAM 20K @ 0x20000000. If adding IRQ handlers, add vectors in startup and update NVIC init.
- CMake explicitly lists sources and include dirs `firmware/Core`, `firmware/Drivers`; add new firmware sources there. Project languages are `C CXX ASM`: drivers and `main.c` are C11, all pure logic modules (`ring_input.cpp`, `ring_rep.cpp`, `ring_game.cpp`, `ring_motion.cpp`) are C++20 with `extern "C"` wrappers and their headers have `extern "C"` guards. Docs: `README.md` (Ukrainian), `docs/ROADMAP.md` (learning/development phases).

## Conventions

- No libc in firmware: use `uart1_write_*` helpers, not `printf`.
- Keep integer types explicit and warning-clean (`-Wconversion` is enabled on firmware).
