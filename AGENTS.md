# AGENTS.md

Bare-metal STM32F103C8T6 (Blue Pill) Ring-Con simulator project. No HAL/CMSIS/libc (`-nostdlib`, `-ffreestanding`). Targets Wokwi Blue Pill simulation (ADC1 basic conversion only; no DMA/PWR/RTC/IWDG in Wokwi).

## Commands

Host logic tests (plain `gcc`; produces `.exe` on Windows):
```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -Ifirmware/Core firmware/Core/ring_input.c tests/test_ring_input.c -o build/test_ring_input
gcc -std=c11 -Wall -Wextra -Wpedantic -Ifirmware/Core firmware/Core/ring_rep.c tests/test_ring_rep.c -o build/test_ring_rep
gcc -std=c11 -Wall -Wextra -Wpedantic -Ifirmware/Core firmware/Core/ring_game.c tests/test_ring_game.c -o build/test_ring_game
gcc -std=c11 -Wall -Wextra -Wpedantic -Ifirmware/Drivers firmware/Drivers/ssd1306.c tests/test_ssd1306.c -o build/test_ssd1306
./build/test_ring_input
./build/test_ring_rep
./build/test_ring_game
./build/test_ssd1306
```
`tests/test_ssd1306.c` stubs `i2c1_write()` (so `i2c1.c` is NOT linked there) and checks the framebuffer, font and flush transaction layout on the host.

Firmware build (requires `arm-none-eabi-gcc` + Ninja):
```bash
cmake -B build_arm -G Ninja "-DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi-toolchain.cmake"
cmake --build build_arm
```
Outputs `build_arm/firmware.elf`, `.bin`, `.hex`, `firmware.map`. `wokwi/wokwi.toml` points to `../build_arm/firmware.elf` — rebuild before starting Wokwi. If CMake complains the cache was created at a different path, delete `build_arm/` and reconfigure.

## Architecture

- `firmware/Core/ring_input.{c,h}`: pure platform-independent signal path: 8-sample moving average → signed `bend` (−1000..+1000) → `RingState` (`NEUTRAL`/`SQUEEZE`/`PULL`) with enter(300)/release(120) hysteresis. Struct exposes `filtered_raw`. Keep MCU headers out so host tests compile.
- `firmware/Core/ring_rep.{c,h}`: detects squeeze edges; returns `RING_EVENT_SQUEEZE_START/END`, counts completed reps and hold duration. Time math uses unsigned subtraction (wrap-safe).
- `firmware/Core/ring_game.{c,h}`: "charge, attack, guard" game. Returns a `RingGameResult` struct (flags `attack`/`miss`/`guard`/`round_end`/`round_won`) so one update can report several things.
  - SQUEEZE: charge up to 1000 ms; release ≥300 ms → ATTACK worth `charge_ms / 100` points (3..10), shorter → MISS.
  - PULL: hold ≥300 ms then release → GUARD +2 points; shorter ignored.
  - Round: 30 s, target 30 points; round end resets score and increments level on win, tracks `best_score`. Call every sample to accumulate timers.
- `firmware/Core/main.c`: ADC calibration (average 32 samples at startup), 20 ms sampling, 200 ms report, LED on while not neutral, prints state/rep/game events over UART, refreshes OLED every 500 ms.
- `firmware/Drivers/stm32f103_hal_bare.{c,h}`: board init + `board_adc1_read()`, UART helpers with bounded waits, SysTick 1 ms, active-low LED PC13, `wfi`.
- `firmware/Drivers/i2c1.{c,h}`: register-level I2C1 on PB6 (SCL) / PB7 (SDA), standard mode 100 kHz, bounded waits; `i2c1_write`, `i2c1_write_reg`, `i2c1_read_regs`, `i2c1_probe` for future MPU6050 work. Failures are classified via `i2c1_status()` (`BUSY`/`START`/`ADDR`/`DATA`/`RX`) with `i2c1_last_sr1()`/`i2c1_last_sr2()` snapshots; `main.c` prints them plus an I2C scan when the OLED does not answer.
- **I2C needs pull-ups:** PB6/PB7 are AF open-drain, and STM32F1 has no internal pull-ups in that mode, so `wokwi/diagram.json` has 4.7k resistors (`r_sda`, `r_scl`) from both lines to 3V3. Without them the bus floats and nothing ACKs.
- `firmware/Drivers/ssd1306.{c,h}`: SSD1306 128x64 at 0x3C, 128x64 framebuffer, 5x7 font (supports space..'Z'; lowercase is uppercased). Full-screen flush is blocking (~90 ms at 100 kHz), which is why it runs every 500 ms, not per sample.
- Hardware mapping: slider `SIG` → `PA0` (ADC1_IN0), LED `PC13` active-low, USART1 TX `PA9` 115200 8N1 at 8 MHz HSI; OLED `SDA`→`PB7`, `SCL`→`PB6`, powered from 3V3. Wokwi diagram slider initial value 512, placed left of the board, OLED on the right.
- `startup_stm32f103xb.s` + `linker.ld`: copied from SmartButtonController; Flash 64K @ 0x08000000, RAM 20K @ 0x20000000. If adding IRQ handlers, add vectors in startup and update NVIC init.
- CMake explicitly lists sources and include dirs `firmware/Core`, `firmware/Drivers`; add new `.c` files there.

## Conventions

- No libc in firmware: use `uart1_write_*` helpers, not `printf`.
- Keep integer types explicit and warning-clean (`-Wconversion` is enabled on firmware).
