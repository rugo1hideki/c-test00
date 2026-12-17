# Roadmap розвитку RingConController

Навчальний план: від bare-metal C до C++20 + HAL/LL/CMSIS + FreeRTOS + CAN.
Позначки: `[x]` зроблено, `[ ]` заплановано.

## Фаза 0. Інфраструктура (зроблено)

- [x] Каталог `F:\c++examples\RingConController`, Git-історія збережена.
- [x] Host-збірка через CMake (`build_host`) + CTest.
- [x] GoogleTest для C++ модулів (`tests/test_ring_queue.cpp`).
- [x] GitHub Actions: `host-tests` + `arm-firmware` (`.github/workflows/ci.yml`).
- [x] Перший C++20 модуль: `firmware/Core/ring_queue.hpp`.
- [x] Створити GitHub-репозиторій і зробити `git push`.
- [x] Перевірити, що обидві задачі CI зелені на GitHub.

## Фаза 1. C та сучасний C++ (2–3 місяці)

- [x] Переписати `ring_motion` на C++20 (`ring_motion.hpp/.cpp`) + GoogleTest; C-обгортка для `main.c`, збірка ARM з `-fno-exceptions -fno-rtti`.
- [x] Переписати `ring_input`, `ring_rep`, `ring_game` на C++20 (C++ ядро + `extern "C"` обгортка) + GoogleTest.
- [x] `RingQueue` → застосувати в логіці (`ring_history`: історія семплів 500 мс) і додати тести з ASan/UBSan (окрема задача CI `sanitizers`, `-DRING_SANITIZE=ON`).
- [ ] Розібратися з `constexpr`, `std::optional`, `std::span`, move-семантикою, `noexcept`.
- [x] Додати `clang-format` / `clang-tidy` у CI (`.clang-format`, `.clang-tidy`, задачі `format` і `tidy`).
- [x] Внести `STRIKE` і нахил у `ring_game`: удар — атака 5..10 очок за `|tilt|`, нові тести (54 разом із C-тестом).
- [ ] (Опційно) Покриття коду тестами (gcov/lcov) для host-збірки.

## Фаза 2. STM32 HAL/LL/CMSIS + переривання + DMA + FreeRTOS (3 місяці)

- [ ] Новий CubeMX-проєкт для STM32F103: LL для GPIO/UART/I2C/SPI, HAL де зручніше.
- [ ] Порт драйверів по одному: UART (DMA + IDLE), I2C, ADC, OLED, MPU6050.
- [ ] FreeRTOS: задачі `SensorTask`, `GameTask`, `DisplayTask`, `CliTask`, `LogTask`.
- [ ] Черги/повідомлення: ISR → задача (`FromISR` API), мʼютекс/задача для I2C.
- [ ] Статична памʼять (`configSUPPORT_STATIC_ALLOCATION`), вимірювання стеку (high-water mark).
- [ ] SPI-пристрій: microSD / W25Q32 / SPI-дисплей, DMA, робота за даташитом.
- [ ] IWDG, обробка помилок I2C, stack-overflow hook.
- [ ] Усі host-тести логіки зелені, прошивка працює в Wokwi (де можливо).

## Фаза 3. CAN + шлюз (2 місяці)

- [ ] Залізо: 2× Blue Pill + 2× SN65HVD230 + термінація 120 Ω.
- [ ] bxCAN: ініціалізація, baud rate/bit timing, фільтри, переривання.
- [ ] Протокол: кадри стану кільця/ударів/нахилу, команди, heartbeat, CRC.
- [ ] Обробка помилок: bus-off, TEC/REC, відновлення, діагностика.
- [ ] UART-шлюз на ПК + host-парсер на C++ з GoogleTest.
- [ ] Тести відмов + захоплення логічним аналізатором (PulseView) у README.

## Фаза 4. Портфоліо (1 місяць)

- [ ] Схема в KiCad + BOM + пояснення вибору компонентів.
- [ ] README: архітектура, діаграма задач, карта памʼяті, тест-план.
- [ ] Релізи з тегами (`v1.0`), issue-трекер, self-review PR.
- [ ] (Опційно) UART/CAN bootloader (IAP), CANopen basics, перехід на STM32G4/F4.
