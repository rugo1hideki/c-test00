# RingConController (STM32F103C8T6 Blue Pill — Bare-Metal C)

Навчальний проєкт: відтворення логіки Ring-Con (гнучкий контролер із Ring Fit Adventure) у симуляторі Wokwi.
Залізо — STM32F103C8T6 Blue Pill, без HAL/CubeMX/libc, пряма робота з регістрами.

## Що вже працює (етап 1)

- Читання слайдер-потенціометра через `ADC1` (channel 0, `PA0`).
- Автокалібрування нейтрального положення при старті (середнє 32 семплів).
- Перетворення сирого ADC `0..4095` у двоспрямований згин `-1000..+1000`.
- Визначення стану з гістерезисом: `NEUTRAL`, `SQUEEZE` (вліво/менше центру), `PULL` (вправо/більше центру).
- Вивід у Serial Monitor кожні 200 мс + події зміни стану.
- Вбудований LED `PC13` світиться, коли стан не `NEUTRAL`.

## Збірка прошивки

```bash
cmake -B build_arm -G Ninja "-DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi-toolchain.cmake"
cmake --build build_arm
```

Потрібні `arm-none-eabi-gcc`, `cmake`, `ninja`. Результат: `build_arm/firmware.elf`, `.bin`, `.hex`.

## Запуск у Wokwi

1. Зібрати прошивку (див. вище).
2. Відкрити папку `wokwi/` у VS Code з розширенням Wokwi і натиснути Start Simulation.
   `wokwi.toml` вказує на `../build_arm/firmware.elf`, а `diagram.json` — на Blue Pill + слайдер.
3. Відкрити Serial Monitor (115200 бод). При старті слайдер має бути приблизно посередині (значення 512 у діаграмі).
4. Керування слайдером: клікнути на нього, далі `Left/Right` (точно), `PageUp/PageDown` (грубо), `Home/End` (крайні положення).
   - Вліво від центру → `SQUEEZE`
   - Вправо від центру → `PULL`
   - Біля центру → `NEUTRAL`

Очікуваний вивід:

```text
RingConController booted (STM32F103 Bare-Metal)
Calibrated neutral ADC=2048
Move slider: left = SQUEEZE, right = PULL
raw=2048 bend=0 state=NEUTRAL
EVENT: -> SQUEEZE
raw=1248 bend=-390 state=SQUEEZE
```

## Тести логіки на ПК

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -Ifirmware/Core firmware/Core/ring_input.c tests/test_ring_input.c -o build/test_ring_input
./build/test_ring_input
```

## Структура

| Файл | Призначення |
|------|-------------|
| `firmware/Core/ring_input.{c,h}` | Платформо-незалежна обробка ADC → згин → стан |
| `firmware/Core/main.c` | Калібрування, цикл опитування, вивід, LED |
| `firmware/Drivers/stm32f103_hal_bare.{c,h}` | GPIO, ADC1, USART1, SysTick, WFI |
| `firmware/Drivers/stm32f103_regs.h` | Регістри STM32F103 |
| `startup_stm32f103xb.s`, `linker.ld` | Старт і карта пам’яті |
| `tests/test_ring_input.c` | Host-тести логіки |
| `wokwi/` | Конфіг і схема Wokwi |

## Обмеження Wokwi для STM32F103C8

- ADC1 працює лише в базовому режимі (без DMA, scan, injected, ADC2).
- PWR/RTC/IWDG/DMA не симулюються — глибокий сон тут не перевірити.
- I2C, SPI, USART, GPIO, EXTI, TIM1/2/3/4, SysTick працюють.

## Наступні етапи

1. Фільтр сигналу (ковзне середнє), лічильник повторень і події `START/END`.
2. Проста гра/тренування в Serial Monitor (зарядити → атакувати, рахунок).
3. MPU6050 по I2C (`PB6`/`PB7`) для визначення руху.
