# RingConController (STM32F103C8T6 Blue Pill — Bare-Metal, C + C++20)

Навчальний проєкт: відтворення логіки Ring-Con (гнучкий контролер із Ring Fit Adventure) у симуляторі Wokwi.
Залізо — STM32F103C8T6 Blue Pill, без HAL/CubeMX/libc, пряма робота з регістрами.

## Що вже працює (етап 5)

- Читання слайдер-потенціометра через `ADC1` (channel 0, `PA0`).
- Автокалібрування нейтрального положення при старті (середнє 32 семплів).
- Ковзне середнє (8 семплів) для придушення шуму/різких сплесків.
- Перетворення відфільтрованого ADC у двоспрямований згин `-1000..+1000`.
- Визначення стану з гістерезисом: `NEUTRAL`, `SQUEEZE` (вліво), `PULL` (вправо).
- Лічильник повторень: події `SQUEEZE_START` / `SQUEEZE_END`, `completed_reps`, час утримання.
- Гра «заряди, атакуй, захищайся»:
  - `SQUEEZE` — тримай до 1 с, заряд 0..100%; відпустив після ≥300 мс → `ATTACK!` на `charge_ms / 100` очок (3..10), коротше → `MISS!`;
  - `PULL` — тримай ≥300 мс і відпусти → `GUARD!` +2 очки;
  - `STRIKE` (удар кільцем, подія від MPU6050) — атака на **5 очок + до 5 бонусу** за силу нахилу `|tilt|`
    (5 очок при рівному кільці, 10 при `|tilt| >= 1000`); у Serial — `STRIKE ATTACK! +N score=..`;
  - раунд триває **30 с**, ціль — **30 очок**; якщо набрав ціль, раунд виграно, рівень зростає; інакше раунд програно;
  - після завершення раунду автоматично стартує новий, `best` зберігається.
- **OLED SSD1306 128x64 по I2C** (`PB6` = SCL, `PB7` = SDA, 100 кГц):
  - показує очки/ціль, таймер, заряд, стан, повторення, найкращий результат, рівень, раунд, рух і нахил.
- **MPU6050 (акселерометр + гіроскоп) на тій самій шині I2C** (`0x68`, `AD0`→GND):
  - діапазони ±2 g та ±250 °/с, фільтр DLPF `0x03`;
  - **нахил (`tilt`)** `-1000..+1000`: `ax * 1000 / (|ax| + |az|)` без `atan()` і `float`;
    при рівному кільці (гравітація на Z) це 0, при нахилі 45° — близько ±500; легке згладжування 3/4;
    якщо `|ax| + |az|` замалий (шум ~0.02 g), нахил не оновлюється;
  - **сила руху (`swing`)**: `|gx| + |gy| + |gz|` у °/с, згладжування 3/4;
  - **удар (`STRIKE`)**: сума осей гіроскопа ≥ **150 °/с** — удар, поки рух не впаде ≤ **60 °/с**
    (гістерезис, щоб один помах не рахувався кілька разів) і поки не мине **350 мс** після попереднього удару;
    лічильник ударів `strikes`;
  - якщо MPU6050 не відповідає, гра працює далі: в Serial буде `MPU6050: not available (...) - motion disabled`,
    а в OLED замість руху — `SWING - NO IMU`;
  - удар (за правилами вище) зараховується грі як атака `STRIKE ATTACK!` з очками за нахил `tilt`.
- **Історія семплів 500 мс** (`ring_history`, на основі C++ шаблону `ring::RingQueue`): ковзне вікно з останніх
  25 семплів (25 × 20 мс); у Serial Monitor додано `avgBend=..` (середній згин за вікно) та `peakSwing=..`
  (пікова сила руху в °/с за вікно).
- Вивід у Serial Monitor кожні 200 мс (додано `tilt=.. swing=..dps str=.. avgBend=.. peakSwing=..`; подія `STRIKE! #n ...`).
- Вбудований LED `PC13` світиться, коли стан не `NEUTRAL`.

## Збірка прошивки

```bash
cmake -B build_arm -G Ninja "-DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi-toolchain.cmake"
cmake --build build_arm
```

Потрібні `arm-none-eabi-gcc`, `arm-none-eabi-g++`, `cmake`, `ninja`. Результат: `build_arm/firmware.elf`, `.bin`, `.hex`.
Прошивка змішана: C11 для драйверів і `main.c`, C++20 для всієї чистої логіки (`ring_input.cpp`, `ring_rep.cpp`,
`ring_game.cpp`, `ring_motion.cpp`). Кожен логічний модуль має C++ ядро в `namespace ring` і тонку `extern "C"` обгортку,
тому `main.c` не змінювався. C++ збирається з `-fno-exceptions -fno-rtti -fno-threadsafe-statics`, тому прошивка,
як і раніше, лінкується з `-nostdlib` без libstdc++ і без `memset`/libc.

## Запуск у Wokwi

1. Зібрати прошивку (див. вище).
2. Відкрити папку `wokwi/` у VS Code з розширенням Wokwi і натиснути Start Simulation.
   `wokwi.toml` вказує на `../build_arm/firmware.elf`; `diagram.json` містить Blue Pill, слайдер, OLED і MPU6050.
3. Відкрити Serial Monitor (115200 бод). При старті слайдер має бути приблизно посередині (значення 512 у діаграмі).
   У лозі має з’явитися `OLED: OK at 0x3C` та `MPU6050: OK at 0x68`.
4. Керування слайдером: клікнути на нього, далі `Left/Right` (точно), `PageUp/PageDown` (грубо), `Home/End` (крайні положення).
   - Вліво від центру → `SQUEEZE` (утримуй для заряду)
   - Вправо від центру → `PULL` (утримуй ≥300 мс для захисту)
   - Біля центру → `NEUTRAL`
5. На OLED має бути екран гри; в Serial Monitor — детальні події.

### Як перевірити MPU6050 у Wokwi

MPU6050 у Wokwi не має повзунків на екрані: його показники задаються атрибутами
`accelX/Y/Z` (у g) та `rotationX/Y/Z` (у °/с) у `wokwi/diagram.json` (або через Automation Scenario).
Відредагуй атрибути деталі `imu` і перезапусти симуляцію (Stop → Start):

- **Нахил:** постав `"accelX": "0.707"`, `"accelZ": "0.707"` (і `"accelY": "0"`).
  Через кілька семплів на OLED у рядку `ROUND n TILT ...` з’явиться близько `TILT 500` (для `-0.707` — `TILT -500`).
  При `"accelX": "0"`, `"accelZ": "1"` нахил повертається до 0.
- **Удар:** постав `"rotationX": "200"` (це 200 °/с, більше порогу 150).
  У Serial з’явиться `STRIKE! #1 swing=...dps tilt=...` (там `swing` — уже згладжене значення, тому в першому семплі воно менше за 200), на OLED лічильник `ST ...` зросте на 1, а гра додасть очки й надрукує `STRIKE ATTACK! +N score=...`.
  Потім постав `"rotationX": "0"` і знову `"200"` — буде `STRIKE! #2` (один і той самий помах двічі не рахується,
  поки рух не впаде нижче 60 °/с і не мине 350 мс).
- `"rotationY"` або `"rotationZ"` працюють так само — сума всіх трьох осей формує `swing`.

Якщо встановлено `wokwi-cli`, той самий сценарій можна прогнати автоматично з кореня репозиторію:
`wokwi-cli wokwi --scenario wokwi/shake.yaml` (файл `wokwi/shake.yaml` уже підготовлено).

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
SWING 142 ST 3
ROUND 3 TILT 512
```

Рядки 7–8 показують рух: `SWING <°/с> ST <кількість ударів>` (або `SWING - NO IMU`, якщо датчик не знайдено)
та `ROUND <n> TILT <нахил -1000..+1000>`. Кількість атак/захисту (`ATK`/`GRD`) лишилася в Serial і в підсумку раунду.

Екран оновлюється раз на 500 мс: повне пересилання кадру 128x64 по I2C на 100 кГц займає ~90 мс, тому частіше немає сенсу.

Приклад виводу:

```text
RingConController booted (STM32F103 Bare-Metal)
OLED: OK at 0x3C
MPU6050: OK at 0x68
Calibrated neutral ADC=2048
SQUEEZE hold+release = ATTACK; PULL hold+release = GUARD
Shake the IMU = STRIKE
Round: 30s, target 30 points
--- ROUND 1 START ---
raw=2048 filt=2048 bend=0 state=NEUTRAL charge=0% left=30s score=0/30 lvl=1 reps=0 tilt=0 swing=0dps str=0 avgBend=0 peakSwing=0
EVENT: -> SQUEEZE
SQUEEZE_START
SQUEEZE_END  REP #1 held=500ms
EVENT: -> NEUTRAL
ATTACK! +5 score=5/30
STRIKE! #1 swing=50dps tilt=0
STRIKE ATTACK! +5 score=10/30
```

## Тести логіки на ПК (CMake + CTest + GoogleTest)

Звичайна (не ARM) конфігурація CMake збирає лише host-тести; ARM-прошивка при цьому не чіпається
(гілка `if(CMAKE_CROSSCOMPILING)` у `CMakeLists.txt`). Потрібні `cmake`, `ninja` і компілятор C++20
(`g++` / MinGW). GoogleTest завантажується автоматично під час першого `configure` (потрібен інтернет).

```bash
cmake -B build_host -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build_host
ctest --test-dir build_host --output-on-failure
```

CTest запускає 54 тести: 1 C-тест (`ssd1306`) і 53 тести GoogleTest —
10 для `ring_queue`, 8 для `ring_input`, 5 для `ring_rep`, 10 для `ring_game`, 12 для `ring_motion`, 8 для `ring_history`
(кожен `TEST(...)` — окремий тест; GoogleTest-бінарники лінкують справжні `firmware/Core/*.cpp`, що йдуть у прошивку).

Додатково можна зібрати host-тести з **AddressSanitizer + UndefinedBehaviorSanitizer** (ловлять вихід за межі масиву,
некоректні приведення, переповнення знакових чисел, use-after-free тощо):

```bash
cmake -B build_san -G Ninja -DCMAKE_BUILD_TYPE=Debug -DRING_SANITIZE=ON
cmake --build build_san
ctest --test-dir build_san --output-on-failure
```

На Windows у MSYS2 UCRT64 немає бібліотек `libasan`/`libubsan`, тому там цей режим не збереться — його запускає
окрема задача CI `sanitizers` на Ubuntu.

Що перевіряється:
- `test_ssd1306` підміняє `i2c1_write()` заглушкою, тому драйвер OLED перевіряється без заліза:
  розмір і порядок транзакцій, кадр 128x64, шрифт, вивід чисел (у т.ч. від’ємних), край екрана;
- `test_ring_input` (C++20, GoogleTest) — ковзне середнє, відкидання сплеску, перерахунок ADC → `bend`,
  вхід у `SQUEEZE`/`PULL` з гістерезисом 300/120, прямий перехід між станами, обмеження `bend`, назви станів,
  `NULL`-аргументи C-обгортки;
- `test_ring_rep` (C++20, GoogleTest) — події `SQUEEZE_START`/`SQUEEZE_END`, лічильник повторень, час утримання,
  `PULL` не рахується, переповнення 32-бітного лічильника часу, назви подій, C-обгортка;
- `test_ring_game` (C++20, GoogleTest) — заряд і атака 3..10 очок, промах при короткому натиску, межа 300 мс,
  захист +2 очки, удар `STRIKE` як атака з очками 5..10 за нахилом (і затисканням екстремальних значень `tilt`),
  завершення раунду (програш/виграш), зростання рівня, скидання очок, C-обгортка;
- `test_ring_motion` (C++20, GoogleTest, той самий `ring_motion.cpp`, що йде в прошивку) — чиста логіка руху:
  нахил ±500, шумовий поріг, межі, удари + cooldown, гістерезис (60/150 °/с), swing,
  `NULL`-аргументи C-обгортки та те, що C API коректно викликає C++ реалізацію;
- `test_ring_queue` (C++20, GoogleTest) — шаблонна черга `ring::RingQueue<T, Capacity>` без динамічної памʼяті:
  FIFO-порядок, переповнення, обхід по колу, `front()`, доступ за індексом `operator[]` (від найстарішого до найновішого),
  `clear()`, структури й move-only типи, а також використання у `constexpr` (перевірка компілятором під час збірки);
- `test_ring_history` (C++20, GoogleTest) — ковзне вікно 500 мс на базі `RingQueue`: порожнє вікно, наповнення,
  витіснення найстаріших семплів, середній `bend` (у т.ч. від’ємні значення й округлення до нуля), піковий `swing`
  із «забуванням» витісненого піку, `clear()`, C-фасад `ring_history_*` зі статичним вікном.

Драйвер MPU6050 (`mpu6050.c`) окремо на ПК не тестується — він лише читає регістри через `i2c1`.
Старі команди ручного `gcc build/test_*` більше не потрібні, але окремі тести можна запускати так:
`ctest --test-dir build_host -R ring_queue --output-on-failure` або `./build_host/tests/test_ring_queue`.

### C++-модуль `firmware/Core/ring_queue.hpp`

Приклад сучасного C++ для вбудованих систем (C++20, header-only, без купи та винятків):

- `template <typename T, std::size_t Capacity> class ring::RingQueue` — кільцева черга фіксованої місткості;
- сховище — `std::array<T, Capacity>` всередині обʼєкта, розмір відомий на етапі компіляції;
- `push(const T&)` / `push(T&&)` повертають `false`, якщо черга повна (нічого не перезаписує);
- `pop()` повертає `std::optional<T>` (`std::nullopt`, якщо порожня), `front()` — вказівник або `nullptr`,
  `operator[](i)` — доступ за логічним порядком (`0` — найстаріший елемент);
- `constexpr`/`noexcept`/`[[nodiscard]]`/`static_assert` — помилки ловляться ще під час компіляції;
- уже використовується в прошивці: модуль `ring_history` зберігає в `RingQueue` останні 25 семплів (500 мс)
  для середнього `bend` і пікового `swing`; у RTOS черга стане в пригоді для передачі подій ISR → задача.

### C++-модулі `ring_input`, `ring_rep`, `ring_game`, `ring_motion`

Усі чотири модулі чистого логіки переписані на C++20 за одним зразком:

- `ring_input.{h,hpp,cpp}` — `ring::Input` (`RingInput`), `ring::State` (`RingState`), `ring::input_init/input_update/state_name`;
- `ring_rep.{h,hpp,cpp}` — `ring::RepCounter`, `ring::Event`, `ring::rep_init/rep_update/event_name`;
- `ring_game.{h,hpp,cpp}` — `ring::Game`, `ring::GameResult`, `ring::game_init/game_update/strike_points/game_charge_percent/game_time_left_ms`;
  `game_update` приймає ще `strike` (одноразова подія удару) і `tilt` (нахил) — удар додає 5..10 очок як атаку;
- `ring_history.{h,hpp,cpp}` — `ring::History` (`RingQueue<HistorySample, 25>`), `ring::history_push/clear/size/average_bend/peak_swing`,
  статичне вікно в `.bss` і C-фасад `ring_history_reset/add/count/avg_bend/peak_swing`.

Спільне для них:
- C++ API в `namespace ring` (`inline constexpr` константи, посилання замість вказівників, `const`, `noexcept`,
  `[[nodiscard]]`), реалізація — у `.cpp`;
- тонка C-обгортка `extern "C"` у тому ж `.cpp` (`ring_input_init`, `ring_rep_update`, `ring_game_init`, ...),
  щоб `main.c` залишився на C без змін; `NULL`-вказівники перевіряються і не призводять до падіння;
- C-заголовки `ring_input.h`, `ring_rep.h`, `ring_game.h`, `ring_motion.h`, `mpu6050.h` мають
  `#ifdef __cplusplus extern "C"` — стандартна межа C/C++ ABI;
- прошивка компілює ці `.cpp` через `arm-none-eabi-g++` з `-fno-exceptions -fno-rtti -fno-threadsafe-statics`
  і лінкується без libstdc++ (`-nostdlib`);
- у `ring_game_init` поля заповнюються явно: агрегатне `Game{}` могло перетворитися на виклик `memset`,
  якого без libc немає (лінкер це зловив — гарний приклад, чому `-nostdlib` треба перевіряти збіркою ARM).

### Форматування та статичний аналіз

- `.clang-format` — стиль проєкту (4 пробіли, 100 колонок, дужки «приєднані», `case` з відступом).
  Перевірка: `clang-format --dry-run --Werror <файли>`; виправлення: `clang-format -i <файли>`.
  У CI задача `format` перевіряє всі відстежувані `*.c/*.h/*.cpp/*.hpp`.
- `.clang-tidy` — набір перевірок `bugprone-*`, `clang-analyzer-*`, `modernize-*`, `performance-*`, `portability-*`
  (без шумних правил на кшталт trailing return type чи C-масивів) для C++ логіки й тестів. Локально після
  `cmake -B build_host`:
  `clang-tidy -p build_host --warnings-as-errors='*' firmware/Core/ring_game.cpp` (або будь-який інший файл зі списку).
  У CI задача `tidy` проганяє всі `firmware/Core/ring_*.cpp` і `tests/test_ring_*.cpp`; якщо є зауваження,
  вони дублюються в Summary запуску.

### Безперервна інтеграція (GitHub Actions)

`.github/workflows/ci.yml` після кожного `push`/`pull request` запускає п'ять задач:
- `host-tests` — `cmake -B build_host -G Ninja`, збірка й `ctest` (54 тести);
- `sanitizers` — ті самі тести з `-DRING_SANITIZE=ON` (AddressSanitizer + UndefinedBehaviorSanitizer);
- `format` — перевірка `clang-format --dry-run --Werror`;
- `tidy` — статичний аналіз `clang-tidy --warnings-as-errors='*'` для C++ логіки й тестів;
- `arm-firmware` — завантажує офіційний ARM GNU Toolchain `13.2.rel1` (у ньому є `arm-none-eabi-g++`) і збирає `build_arm/firmware.elf`.

## Структура

| Файл | Призначення |
|------|-------------|
| `firmware/Core/ring_input.{h,hpp,cpp}` | C++20: ковзне середнє, ADC → згин → стан з гістерезисом + C-обгортка |
| `firmware/Core/ring_rep.{h,hpp,cpp}` | C++20: події `SQUEEZE_START/END`, лічильник повторень + C-обгортка |
| `firmware/Core/ring_game.{h,hpp,cpp}` | C++20: гра заряд/атака, захист, удар (STRIKE + нахил), раунд, цілі + C-обгортка |
| `firmware/Core/ring_motion.{h,hpp,cpp}` | Чиста логіка руху на C++20 + C-обгортка: нахил, swing, удари/cooldown |
| `firmware/Core/ring_queue.hpp` | C++20 кільцева черга фіксованої місткості (використовується в `ring_history`) |
| `firmware/Core/ring_history.{h,hpp,cpp}` | C++20: ковзне вікно 500 мс на `RingQueue` (середній bend, піковий swing) + C-фасад |
| `firmware/Core/main.c` | Калібрування, цикл опитування, UART, OLED, LED, IMU |
| `firmware/Drivers/stm32f103_hal_bare.{c,h}` | GPIO, ADC1, USART1, SysTick, WFI |
| `firmware/Drivers/i2c1.{c,h}` | I2C1 на PB6/PB7, 100 кГц |
| `firmware/Drivers/ssd1306.{c,h}` | Драйвер OLED, framebuffer 128x64, шрифт 5x7 |
| `firmware/Drivers/mpu6050.{c,h}` | Драйвер MPU6050: init (WHO_AM_I, wake, ±2g/±250°/s), burst-читання |
| `firmware/Drivers/stm32f103_regs.h` | Регістри STM32F103 |
| `startup_stm32f103xb.s`, `linker.ld` | Старт і карта пам’яті |
| `tests/test_ssd1306.c`, `tests/test_ring_{input,rep,game,motion,history,queue}.cpp` | Host-тести (CTest + GoogleTest) |
| `.github/workflows/ci.yml` | CI: host-тести + ARM-збірка |
| `wokwi/` | Конфіг і схема Wokwi |

## Обмеження Wokwi для STM32F103C8

- ADC1 працює лише в базовому режимі (без DMA, scan, injected, ADC2).
- PWR/RTC/IWDG/DMA не симулюються — глибокий сон тут не перевірити.
- I2C, SPI, USART, GPIO, EXTI, TIM1/2/3/4, SysTick працюють.

## Наступні етапи

1. (Опційно) Покриття тестами gcov/lcov для host-збірки.
2. Перехід на STM32CubeMX + HAL/LL/CMSIS і FreeRTOS (задачі, черги, ISR → задача) — див. `docs/ROADMAP.md`.
