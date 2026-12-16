# RingConController (STM32F103C8T6 Blue Pill — Bare-Metal C)

Навчальний проєкт: відтворення логіки Ring-Con (гнучкий контролер із Ring Fit Adventure) у симуляторі Wokwi.
Залізо — STM32F103C8T6 Blue Pill, без HAL/CubeMX/libc, пряма робота з регістрами.

## Що вже працює (етап 3)

- Читання слайдер-потенціометра через `ADC1` (channel 0, `PA0`).
- Автокалібрування нейтрального положення при старті (середнє 32 семплів).
- Ковзне середнє (8 семплів) для придушення шуму/різких сплесків.
- Перетворення відфільтрованого ADC у двоспрямований згин `-1000..+1000`.
- Визначення стану з гістерезисом: `NEUTRAL`, `SQUEEZE` (вліво), `PULL` (вправо).
- Лічильник повторень: події `SQUEEZE_START` / `SQUEEZE_END`, `completed_reps`, час утримання.
- Гра «заряди, атакуй, захищайся»:
  - `SQUEEZE` — тримай до 1 с, заряд 0..100%; відпустив після ≥300 мс → `ATTACK!` на `charge_ms / 100` очок (3..10), коротше → `MISS!`;
  - `PULL` — тримай ≥300 мс і відпусти → `GUARD!` +2 очки (короткий рух просто ігнорується);
  - раунд триває **30 с**, ціль — **30 очок**; якщо набрав ціль, раунд виграно (`WON`), рівень зростає; інакше `LOST`;
  - після завершення раунду автоматично стартує новий, `best` зберігається.
- Вивід у Serial Monitor кожні 200 мс: сирий/фільтрований ADC, згин, стан, заряд, час раунду, очки, рівень, повторення.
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
   - Вліво від центру → `SQUEEZE` (утримуй для заряду)
   - Вправо від центру → `PULL` (утримуй ≥300 мс для захисту)
   - Біля центру → `NEUTRAL`
5. Спробуй гру:
   - `SQUEEZE` ~0.5–1 с → поверни в центр: `SQUEEZE_END`, `REP #1`, `ATTACK! +7 score=7/30`;
   - коротке утримання (<300 мс) → `MISS!`;
   - `PULL` ≥300 мс і поверни в центр → `GUARD! +2 score=...`;
   - через 30 с побачиш `--- ROUND END: WON/LOST best=... level=... ---` і новий раунд.

Приклад виводу:

```text
RingConController booted (STM32F103 Bare-Metal)
Calibrated neutral ADC=2048
SQUEEZE hold+release = ATTACK; PULL hold+release = GUARD
Round: 30s, target 30 points
--- ROUND 1 START ---
raw=2048 filt=2048 bend=0 state=NEUTRAL charge=0% left=30s score=0/30 lvl=1 reps=0
EVENT: -> SQUEEZE
SQUEEZE_START
raw=1248 filt=1348 bend=-341 state=SQUEEZE charge=42% left=29s score=0/30 lvl=1 reps=0
SQUEEZE_END  REP #1 held=500ms
EVENT: -> NEUTRAL
ATTACK! +5 score=5/30
```

## Тести логіки на ПК

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -Ifirmware/Core firmware/Core/ring_input.c tests/test_ring_input.c -o build/test_ring_input
gcc -std=c11 -Wall -Wextra -Wpedantic -Ifirmware/Core firmware/Core/ring_rep.c tests/test_ring_rep.c -o build/test_ring_rep
gcc -std=c11 -Wall -Wextra -Wpedantic -Ifirmware/Core firmware/Core/ring_game.c tests/test_ring_game.c -o build/test_ring_game

./build/test_ring_input
./build/test_ring_rep
./build/test_ring_game
```

(На Windows запускай відповідні `.exe`.)

## Структура

| Файл | Призначення |
|------|-------------|
| `firmware/Core/ring_input.{c,h}` | Ковзне середнє, ADC → згин → стан з гістерезисом |
| `firmware/Core/ring_rep.{c,h}` | Події `SQUEEZE_START/END`, лічильник повторень |
| `firmware/Core/ring_game.{c,h}` | Гра: заряд/атака, захист, раунд, цілі |
| `firmware/Core/main.c` | Калібрування, цикл опитування, вивід, LED |
| `firmware/Drivers/stm32f103_hal_bare.{c,h}` | GPIO, ADC1, USART1, SysTick, WFI |
| `firmware/Drivers/stm32f103_regs.h` | Регістри STM32F103 |
| `startup_stm32f103xb.s`, `linker.ld` | Старт і карта пам’яті |
| `tests/test_*.c` | Host-тести логіки |
| `wokwi/` | Конфіг і схема Wokwi |

## Обмеження Wokwi для STM32F103C8

- ADC1 працює лише в базовому режимі (без DMA, scan, injected, ADC2).
- PWR/RTC/IWDG/DMA не симулюються — глибокий сон тут не перевірити.
- I2C, SPI, USART, GPIO, EXTI, TIM1/2/3/4, SysTick працюють.

## Наступні етапи

1. MPU6050 по I2C (`PB6`/`PB7`) для визначення руху.
2. Красивіший вивід (OLED або додаткові LED).
