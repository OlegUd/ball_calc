# Контекст: баллистический калькулятор, SAMD21 (Arduino M0)

Репозиторий: <https://github.com/OlegUd/ball_calc>
Плата: Arduino M0 (SAMD21G18A, 48 МГц, 32 КБ RAM, 256 КБ Flash)
Фреймворк: PlatformIO, arduino-samd 1.8.14 (заморожен, янв 2024)
Библиотеки: Jarzebski-MPU6050, Jarzebski-BMP085, Adafruit_SSD1306,
Adafruit_GFX, TaskScheduler 2.3.0, Menu (своя), Font_icns (своя)

## Ветки

- `master` — рабочее состояние, всё закоммичено.
- `experiment/i2c-bus-recovery` — НЕУДАВШИЙСЯ эксперимент с
  i2cBusRecovery(). Не мержить. Сохранён для истории.

## Текущее состояние кода (master)

### P0 — баги

1. resetInput() — устранён авто-trigger Use при переходах между экранами.
2. lineState()/updateLineUse() — флаги сбрасываются только при отпускании
   кнопки; use = 1 вместо use = !use.

### P1 — баллистика и UI

3. CalcBC.h: dropAtZero — 0.5 → retardationCoeffRate.
2. Incl.h: MOA_PER_MIL = 3.4377f.
3. Screens.h: дальность по угловому размеру — убраны 36, 27.78, 1.047425.
4. UI: onOffIMU, scopMilMoa, onOffPRS — переключение по Use.
5. .vscode/extensions.json: unwantedRecommendations.
6. scopClick: дефолт 0.10 MIL / 0.25 MOA; синхронизация mlTarget↔moaTarget.
8.5. CkON/CkOFF (screenScope L5); при CkOFF scopClick=1.00, L6 скрыта.
8.6. screenKey L1,2: CkON → lineInt(round), CkOFF → lineFloat.

### L — загрузка / калибровка / сенсоры

L1. Загрузка без показа дефолтов; setup() ждёт Use → screenKey.
L2. Дефолты IMU в Motion → SetIMU.
L3. imitatImu() и _IMIT_CALIB удалены.
L4. Калибровка только из screenMotion → Calibr.
L5. screenSetImu инициализируется из mpu.get*Offset*() — дефолты не затирают.
L6. При нерабочем IMU/PRS toggle защищён readsIMU/readsPRS.

### P2
 1. callbackCalibrateImu: save/restore задач, проверка WHO_AM_I.
 2. failCount (SENSOR_FAIL_LIMIT=5) — disable задачи, readsIMU/PRS = OFF.
    ВНИМАНИЕ: `selectScreen = scrKey;` стоит ВНЕ блока disable (после
    закрывающей `}`) — выбрасывает пользователя при каждом сбое.
    Нужно перенести внутрь с проверкой экрана (scrMotion/scrSetImu).
11.1. screenMotion: при readsIMU==OFF и Use на L2 — выход в Setup, "lost".
      screenSetImu: при readsIMU==OFF выход в Setup (обсудить).
      СТАТУС: не применено в master (обсуждено, но не закоммичено).

## ⚠️ I2C bus stuck на SAMD21 — главная нерешённая проблема

### Результаты теста (декабрь 2026)

| Сценарий | Светодиод | Поведение | Вывод |
| --- | --- | --- | --- |
| Обесточить в screenSetup | Гаснет | NACK, failCount, выброс в Key | Wire не виснет |
| Обесточить в screenMotion | **Тускло** | **Виснет** | **Паразитное питание → SDA stuck** |
| Старт с обесточенным датчиком | — | **Виснет на mpu.begin()** | **То же** |
| Reset на Arduino | — | Загрузка виснет на "датчики не обнаружены" | Шина stuck между перезагрузками |
| Полное обесточивание Arduino | — | Нормальная загрузка без датчиков | Шина очищается только полным снятием питания |

### Попытка i2cBusRecovery() — не удалась

- Функция: 9 тактов SCL + STOP + Wire.begin().
- В сценарии «паразитное питание через pull-up» датчик физически не
  может отпустить SDA — recovery не помогает.
- Сохранено в ветку `experiment/i2c-bus-recovery`, не мержить.

### Что обсуждалось, но НЕ реализовано

- WDT (wdt_samd21 / Adafruit_SleepyDog) — риск цикла перезагрузок,
  если датчик удерживает SDA.
- Аппаратное решение: MOSFET, отключающий питание датчика полностью,
  включая pull-up.
- Принять как ограничение SAMD21 и перейти на RP2040 (чат №2).

## Задачи для чата №1 (доработка кода и структуры)

### Обязательно

1. **Перенести `selectScreen = scrKey;` внутрь блока disable** в
   callbackImuSenser() / callbackPressureSenser(). Сейчас выбрасывает
   при каждом сбое (даже одиночном).
2. **Фикс 11.1** — screenMotion/screenSetImu: выход при readsIMU==OFF.
3. **Обновить резюме/README** — зафиксировать bus stuck как ограничение
   SAMD21, задокументировать ветку experiment/i2c-bus-recovery.

### Структурные (P3)

4. **Config.h** — вынести пины, *SERIAL**, ON/OFF, SENSOR_FAIL_LIMIT
   в единый источник. Убрать _MODULE-ловушку из Incl.h и модулей.
2. **Разнести .h/.cpp** — определения функций из заголовков в .cpp
   (сейчас работает только с одним main.cpp).
3. **Убрать дубли enum пинов** — pin (PinBc.h) и pinMenu (Menu.h).
4. **Убрать static из функций экранов** (axManual, moaTarget, lineWork).

### Отложено

- #9/#16: батарея (АЦП + масштаб заливки) — нужна схема делителя.
- #12: валидация баллистики — эталонные таблицы JBM для 7.62×54R
  (BC 0.49, 11.34 г, 803 м/с, rangeZero 100 м, scopH 46 мм).
- #17: sleep/wake; #18: EEPROM; #19: документация; #20: auto-recovery.

## Ключевые решения (НЕ переобсуждать)

- scopMilMoa — ТИП ПРИЦЕЛА (физическая замена), не режим отображения.
  scopClick в тех же единицах (MIL/MOA), конвертации при делении нет.
- Синхронизация mlTarget↔moaTarget в screenKey — чтобы дальность не
  "прыгала" при смене прицела.
- Клики — целые (round) при CkON.
- На SAMD21 bus recovery на уровне Wire невозможен без WDT/аппаратного
  решения. Дальше копать — тупик. Переход на RP2040 — стратегическое
  решение.

## Файлы (ключевые)

- src/main.cpp — setup, loop, TaskScheduler, callback*.
- src/main.h — включает модули + TaskScheduler.
- src/Screens.h — экраны + outputDisplay + resetInput.
- src/IMUcalib.h — setupMPU6050, calibrateImu, meanSensorsImu.
- src/IMUcalc.h — calculFirstImu, calculImu (комплементарный фильтр).
- src/PRScalc.h — setupBMP085, firstPressureSenser, pressureSenser.
- src/CalcBC.h — calculBc (баллистика).
- src/Incl.h — константы, _WRITE_TO_SERIAL,_MODULE.
- src/PinBc.h — enum pin (дубль с Menu.h).
- lib/Menu/src/Menu.h/.cpp — класс Menu (SSD1306 + кнопки).
- src/Utilit.h — delay_ms, waitSerial.
- src/Helvetica9pt7b.h, src/icns.h — шрифт и иконки.

## Для начала чата №1

Прикрепить текстом: main.cpp, Screens.h, IMUcalib.h, Incl.h, Menu.h,
Menu.cpp, platformio.ini. Ссылка на репозиторий — для контекста (файлы
по URL не читаются).
