# AGENTS.md

Bare-metal STM32F103C8T6 (Blue Pill) Ring-Con simulator project. No HAL/CMSIS/libc (`-nostdlib`, `-ffreestanding`). Targets Wokwi Blue Pill simulation (ADC1 basic conversion only; no DMA/PWR/RTC/IWDG in Wokwi).

## Commands

Host logic tests (plain `gcc`; produces `.exe` on Windows):
```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -Ifirmware/Core firmware/Core/ring_input.c tests/test_ring_input.c -o build/test_ring_input
./build/test_ring_input
```

Firmware build (requires `arm-none-eabi-gcc` + Ninja):
```bash
cmake -B build_arm -G Ninja "-DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi-toolchain.cmake"
cmake --build build_arm
```
Outputs `build_arm/firmware.elf`, `.bin`, `.hex`, `firmware.map`. `wokwi/wokwi.toml` points to `../build_arm/firmware.elf` — rebuild before starting Wokwi. If CMake complains the cache was created at a different path, delete `build_arm/` and reconfigure.

## Architecture

- `firmware/Core/ring_input.{c,h}`: pure platform-independent signal processing: raw ADC → signed `bend` (−1000..+1000) → `RingState` (`NEUTRAL`/`SQUEEZE`/`PULL`) with enter/release hysteresis. Keep free of MCU headers so host tests compile.
- `firmware/Core/main.c`: ADC calibration (average 32 samples at startup), 20 ms sampling, 200 ms serial report, LED on while not neutral. `state_changed` is true only for the update that changed state.
- `firmware/Drivers/stm32f103_hal_bare.{c,h}`: board init + `board_adc1_read()`, UART helpers with bounded waits, SysTick 1 ms, active-low LED PC13, `wfi`.
- Hardware mapping: slider/potentiometer `SIG` → `PA0` (ADC1_IN0, analog input), LED `PC13` active-low, USART1 TX `PA9` 115200 8N1 at 8 MHz HSI. `diagram.json` uses slider initial value 512 (center ≈ ADC 2048) and left = SQUEEZE, right = PULL.
- `startup_stm32f103xb.s` + `linker.ld`: copied from SmartButtonController; Flash 64K @ 0x08000000, RAM 20K @ 0x20000000. If adding IRQ handlers, add vectors in startup and update NVIC init.
- CMake explicitly lists sources and include dirs `firmware/Core`, `firmware/Drivers`; add new `.c` files there.

## Conventions

- No libc in firmware: use `uart1_write_*` helpers, not `printf`.
- Keep integer types explicit and warning-clean (`-Wconversion` is enabled on firmware).
