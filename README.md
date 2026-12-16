# RingConController (STM32F103C8T6 Blue Pill — Bare-Metal C)

Навчальний проєкт: відтворення логіки Ring-Con (гнучкий контролер із Ring Fit Adventure) у симуляторі Wokwi.
Залізо — STM32F103C8T6 Blue Pill, без HAL/CubeMX/libc, пряма робота з регістрами.

## Що вже працює (етап 4)

- Читання слайдер-потенціометра через `ADC1` (channel 0, `PA0`).
- Автокалібрування нейтрального положення при старті (середнє 32 семплів).
- Ковзне середнє (8 семплів) для придушення шуму/різких сплесків.
- Перетворення відфільтрованого ADC у двоспрямований згин `-1000..+1000`.
- Визначення стану з гістерезисом: `NEUTRAL`, `SQUEEZE` (вліво), `PULL` (вправо).
- Лічильник повторень: події `SQUEEZE_START` / `SQUEEZE_END`, `completed_reps`, час утримання.
- Гра «заряди, атакуй, захищайся»:
  - `SQUEEZE` — тримай до 1 с, заряд 0..100%; відпустив після ≥300 мс → `ATTACK!` на `charge_ms / 100` очок (3..10), коротше → `MISS!`;
  - `PULL` — тримай ≥300 мс і відпусти → `GUARD!` +2 очки;
  - раунд триває **30 с**, ціль — **30 очок**; якщо набрав ціль, раунд виграно, рівень зростає; інакше раунд програно;
  - після завершення раунду автоматично стартує новий, `best` зберігається.
- **OLED SSD1306 128x64 по I2C** (`PB6` = SCL, `PB7` = SDA, 100 кГц):
  - показує очки/ціль, таймер, заряд, стан, повторення, найкращий результат, рівень, раунд, атаки/захист.
- Вивід у Serial Monitor кожні 200 мс.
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
   `wokwi.toml` вказує на `../build_arm/firmware.elf`; `diagram.json` містить Blue Pill, слайдер і OLED.
3. Відкрити Serial Monitor (115200 бод). При старті слайдер має бути приблизно посередині (значення 512 у діаграмі).
4. Керування слайдером: клікнути на нього, далі `Left/Right` (точно), `PageUp/PageDown` (грубо), `Home/End` (крайні положення).
   - Вліво від центру → `SQUEEZE` (утримуй для заряду)
   - Вправо від центру → `PULL` (утримуй ≥300 мс для захисту)
   - Біля центру → `NEUTRAL`
5. На OLED має бути екран гри; в Serial Monitor — детальні події.

Якщо OLED не відповідає, у Serial Monitor буде докладна діагностика:

```text
OLED: no answer at 0x3C (reason: address not acknowledged, SR1=0x..., SR2=0x...)
I2C scan: no devices found
Check wiring: SDA=PB7, SCL=PB6, 4.7k pull-ups from both lines to 3V3
Game continues without the screen.
```

Що це означає:

| `reason:` | Причина | Що робити |
|-----------|---------|-----------|
| `address not acknowledged` | ніхто не відповів на адресу 0x3C | перевір SDA/SCL (не переплутані?), живлення OLED, підтяжки |
| `data not accepted` | адреса прийшла, а байти даних — ні | зазвичай апаратна проблема шини/підтяжок |
| `START not generated` / `bus stuck busy` | шина не звільняється | SDA або SCL притиснуті до землі, перевір монтаж |
| `no data received` | не прийшов жоден байт (читання) | для OLED не використовується, знадобиться для MPU6050 |

`I2C scan:` перелічує всі адреси, які відповіли. Якщо там порожньо — проблема фізична (дроти/живлення), а не в коді.

**Важливо:** лінії I2C — це «відкритий стік» (open-drain), тому їм потрібні підтяжки до 3.3 В.
У STM32F103 внутрішні підтяжки в режимі alternate function не працюють, тому в схемі Wokwi стоять
два резистори 4.7 кОм (`r_sda`, `r_scl`) між `3V3` та `B7`/`B6`. На реальній платі ці резистори
зазвичай уже є на модулі OLED — але якщо ні, їх треба додати.

Що на екрані (8 рядків по 21 символу):

```text
RING CON
SCORE 17/30
TIME 27S  REP 3
CHARGE 68%
STATE SQUEEZE
BEST 24  LVL 2
ATK 4  GRD 2
ROUND 3
```

Екран оновлюється раз на 500 мс: повне пересилання кадру 128x64 по I2C на 100 кГц займає ~90 мс, тому частіше немає сенсу.

Приклад виводу:

```text
RingConController booted (STM32F103 Bare-Metal)
OLED: OK
Calibrated neutral ADC=2048
SQUEEZE hold+release = ATTACK; PULL hold+release = GUARD
Round: 30s, target 30 points
--- ROUND 1 START ---
raw=2048 filt=2048 bend=0 state=NEUTRAL charge=0% left=30s score=0/30 lvl=1 reps=0
EVENT: -> SQUEEZE
SQUEEZE_START
SQUEEZE_END  REP #1 held=500ms
EVENT: -> NEUTRAL
ATTACK! +5 score=5/30
```

## Тести логіки на ПК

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

`test_ssd1306` підміняє `i2c1_write()` заглушкою, тому драйвер OLED перевіряється на ПК без заліза:
перевіряються розмір і порядок транзакцій, кадр 128x64, шрифт (великі/малі літери, невідомі символи),
вивід чисел і те, що текст не виходить за правий край екрана.

(На Windows запускай відповідні `.exe`.)

## Структура

| Файл | Призначення |
|------|-------------|
| `firmware/Core/ring_input.{c,h}` | Ковзне середнє, ADC → згин → стан з гістерезисом |
| `firmware/Core/ring_rep.{c,h}` | Події `SQUEEZE_START/END`, лічильник повторень |
| `firmware/Core/ring_game.{c,h}` | Гра: заряд/атака, захист, раунд, цілі |
| `firmware/Core/main.c` | Калібрування, цикл опитування, UART, OLED, LED |
| `firmware/Drivers/stm32f103_hal_bare.{c,h}` | GPIO, ADC1, USART1, SysTick, WFI |
| `firmware/Drivers/i2c1.{c,h}` | I2C1 на PB6/PB7, 100 кГц |
| `firmware/Drivers/ssd1306.{c,h}` | Драйвер OLED, framebuffer 128x64, шрифт 5x7 |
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
2. Ускладнення гри: комбо, цілі на кшталт «3 SQUEEZE + 2 PULL».
