# Эксперемент устранения зависание I2C (смотри ветку `experiment/i2c-bus-recovery`)

Все нижеописанно не дало результат:
>Теперь не переход в scrKey из scrSetup и из scrMotion и шина всегда зависшая (тусклый светодиод).

## 📌 Фиксация по итогам теста [experiment/i2c-bus-recovery]

| Сценарий | Результат | Вывод |
| --- | --- | --- |
| Обесточить в `screenSetup` | Светодиод гаснет, выброс в `screenKey`, работа продолжается | `Wire` вернул NACK, `failCount` сработал |
| **Обесточить в `screenMotion`** | **Светодиод тускло, виснет** | **Паразитное питание → SDA stuck → `Wire` завис** |
| **Старт с обесточенным датчиком** | **Виснет на `mpu.begin()`** | **То же: `Wire` завис внутри `mpu.begin()`** |
| Сброс (reset) на Arduino | Загрузка виснет на «датчики не обнаружены» | Шина остаётся stuck между перезагрузками |
| Полное обесточивание Arduino | Нормальная загрузка без датчиков | Шина очищается только полным снятием питания |

**Главное:** `i2cBusRecovery()` на SAMD21 не панацея. В сценарии «паразитное питание» датчик физически не может отпустить SDA, и recovery не поможет. Нужен либо **WDT** (с риском цикла перезагрузок), либо **аппаратное решение** (например, MOSFET, отключающий питание датчика полностью, включая pull-up), либо **переход на RP2040** с его встроенным recovery.

## Мой пост

>Загружаю, работоспособность полная, нахожусь в `screenSetup`, обесточиваю датчик, вываливаюсь в `screenKey()`, перезагружаю со снятым питанием для датчиком, работоспособность полная, в `screenSetup` отсутствует `screenMotion` в `screenEnvirn` только ручное управление параметрами -  как и должно быть при отключении датчиков.
>
>А вот если отключить питание в `screenMotion`, то на `screenMotion` все виснит, и еще на плате с дачиками есть светодиод, который обозначает, что плата с сенсорами включена (светится ярко), а при зависании на `screenMotion` он светится тускло, если нажать сброс на плате ардуино, то загружается не полность, останавливается и виснет на месте где должен быть вывод "датчики не обнаружены". Нормальная загрузка только обесточиванием ардуино. После выкл/вкл ардуино работоспособность полная как без датчикоы.
>
>Кстати при отключении питания в `screenSetup` светодиод гаснет полностью.

## Решение, которое не принесло результат

Тест оказал, что на SAMD21 `Wire` **действительно может зависнуть**, и показал механизм.

## 🔍 Что показали три сценария

| Сценарий | Светодиод на плате датчиков | Поведение | Что это значит |
| --- | --- | --- | --- |
| Обесточили в `screenSetup` | **Гаснет полностью** | Выброс в `screenKey`, работа продолжается | Шина чистая, `Wire` возвращает NACK → `failCount` сработал |
| Обесточили в `screenMotion` | **Светится тускло** | **Виснет** | **Паразитное питание через I2C**, SDA удерживается → **bus stuck** |
| Старт с обесточенным датчиком | — | Загрузка виснет на `mpu.begin()` | `Wire.endTransmission()` завис **внутри** `mpu.begin()` |

**«Тускло светится» — это ключ.** Датчик потерял основное питание, но получает **паразитное** через pull-up резисторы на SDA/SCL и защитные диоды внутри микросхемы. Он находится в неопределённом состоянии и **удерживает SDA в низком уровне**. `Wire.endTransmission()` ждёт освобождения линии — и висит вечно.

Это классический **I2C bus stuck**. `failCount` от него не спасает — код просто не доходит до проверки `WHO_AM_I`.

## 🛠️ Что реально нужно: bus recovery

Стандартная процедура для I2C: если SDA удерживается в низком уровне, «протолкнуть» **9 тактов SCL вручную** (bit-bang), чтобы подчинённый отпустил SDA. Затем отправить STOP и переинициализировать `Wire`.

### Функция `i2cBusRecovery()` — добавлял в `Utilit.h`

```cpp
...
#include <Wire.h>
...
bool i2cBusRecovery();
...
/**
 * [i2cBusRecovery - восстановление зависшей шины I2C.
 *  Если SDA удерживается в низком уровне (bus stuck), «толкаем» SCL
 *  до 9 раз, пока SDA не освободится, затем шлём STOP и переинициализируем Wire.
 *  Возвращает true, если шина восстановлена.]
 */
bool i2cBusRecovery()
{
  // Пины I2C на Arduino M0: SDA = 20 (PA22), SCL = 21 (PA23)
  const uint8_t SDA_PIN = 20;
  const uint8_t SCL_PIN = 21;

  // Переключаем в GPIO
  pinMode(SDA_PIN, INPUT_PULLUP);
  pinMode(SCL_PIN, OUTPUT);
  digitalWrite(SCL_PIN, HIGH);
  delayMicroseconds(10);

  // Если SDA уже высокий — шина в порядке, выходим
  if (digitalRead(SDA_PIN) == HIGH)
  {
    Wire.begin();
    return true;
  }

  // Толкаем SCL до 9 раз
  for (int i = 0; i < 9; i++)
  {
    digitalWrite(SCL_PIN, LOW);
    delayMicroseconds(5);
    digitalWrite(SCL_PIN, HIGH);
    delayMicroseconds(5);
    if (digitalRead(SDA_PIN) == HIGH) break;   // SDA отпущен
  }

  // STOP: SDA LOW -> SCL HIGH -> SDA HIGH
  pinMode(SDA_PIN, OUTPUT);
  digitalWrite(SDA_PIN, LOW);
  delayMicroseconds(5);
  digitalWrite(SCL_PIN, HIGH);
  delayMicroseconds(5);
  digitalWrite(SDA_PIN, HIGH);
  delayMicroseconds(5);

  // Возвращаем I2C
  pinMode(SDA_PIN, INPUT_PULLUP);
  Wire.begin();

  return (digitalRead(SDA_PIN) == HIGH);
}
```

### Вызывается

**1. В `setupMPU6050()` — перед `mpu.begin()`:**

```cpp
void setupMPU6050()
{
  i2cBusRecovery();   // ← на случай, если датчик оставил шину в stuck с прошлой загрузки
  if (!mpu.begin())
  {
    // ... как сейчас
  }
  // ...
}
```

Это решает сценарий «**старт с обесточенным датчиком**» — после recovery `mpu.begin()` вернёт `false` (NACK), а не зависнет.

**2. В `callbackImuSenser()` — при `failCount >= SENSOR_FAIL_LIMIT`:**

```cpp
void callbackImuSenser()
{
  // double timer = micros();

  static byte failCount = 0;
  if (mpu.fastRegister8(MPU6050_REG_WHO_AM_I) != 0x68) // если не доступен
  {
    if (++failCount >= SENSOR_FAIL_LIMIT)
    {
      taskImuSenser.disable();
      readsIMU = OFF;
      onOffIMU = OFF;
      i2cBusRecovery(); // ← пытаемся спасти шину, чтобы OLED и PRS не пострадали
                        // if (selectScreen == scrMotion || selectScreen == scrSetup)
      selectScreen = scrKey;
      failCount = 0;
      _WRITE_TO_SERIAL("IMU: sensor lost, task disabled", );
    }
  }

  // по флагImu отключения запустить задачу
  // флагImu поднять
  if (taskImuSenser.isFirstIteration())
  {
    calculFirstImu();
#ifdef _SERIAL_IMU_TIMER_FIRST
    _WRITE_TO_SERIAL_DBL(
        (double)(micros() - timer) / 1000, 3,
        " <= (mlsec) taskImuSenser.isFirstIteration"); // 2.01
#endif                                                 //_SERIAL_IMU_TIMER_FIRST
  }
  calculImu();
#ifdef _SERIAL_IMU_TIMER
  _WRITE_TO_SERIAL_DBL((double)(micros() - timer) / 1000, 3,
                       " <= (mlsec) callbackImuSenser"); // 3.03 - 3.05
#endif                                                   //_SERIAL_IMU_TIMER
}
```

**3. То же в `callbackPressureSenser()`** — PRS на той же шине, bus stuck от него тоже возможен.

```cpp
void callbackPressureSenser()
{
  // double timer = micros();

  static byte failCount = 0;

  if (bmp.fastRegister8(BMP085_REG_CHIP_ID) != 0x55) // если не доступен
  {
    if (++failCount >= SENSOR_FAIL_LIMIT)
    {
      taskBarometerSenser.disable();
      readsPRS = OFF; // screenSetup больше не покажет Envirn с PRS
      onOffPRS = OFF;
      i2cBusRecovery(); // ← пытаемся спасти шину, чтобы OLED и PRS не пострадали
                        // if (selectScreen == scrMotion || selectScreen == scrSetup)
      selectScreen = scrKey;
      failCount = 0;
      _WRITE_TO_SERIAL("PRS: sensor lost, task disabled", );
    }
  }
  // по флагPRS отключения запустить задачу
  // флагPRS поднять
  if (taskBarometerSenser.isFirstIteration())
  {
    firstPressureSenser();
#ifdef _SERIAL_PR_TIMER_FIRST
    _WRITE_TO_SERIAL_DBL((double)(micros() - timer) / 1000, 3,
                         " <= (mlsec) firstPressureSenser"); // 0.52
#endif                                                       // _SERIAL_PR_TIMER_FIRST
  }
  pressureSenser();
#ifdef _SERIAL_PR_TIMER
  _WRITE_TO_SERIAL_DBL((double)(micros() - timer) / 1000, 3,
                       " <= (mlsec) pressureSenser"); // 26.00 - 28.00
#endif                                                // _SERIAL_PR_TIMER
}
```

## 🛡️ WDT — нужен ли теперь

Ваш тест показал: **bus stuck реален**. Bus recovery решает **большинство** случаев. Но если recovery не помог (SDA всё ещё в низком уровне), `Wire.endTransmission()` всё равно зависнет.

Тогда нужен **WDT** — как последняя страховка:

- WDT перезагружает МК через 2–4 с, если `loop()` не «кормит» его.
- После перезагрузки `setupMPU6050()` вызывает `i2cBusRecovery()` — и если датчик всё ещё удерживает SDA, recovery попытается освободить.

**Но:** если датчик физически обесточен и паразитное питание удерживает SDA, recovery может не помочь (некому отпускать SDA). Тогда WDT → перезагрузка → recovery → снова зависание → WDT → … **бесконечный цикл перезагрузок**. Это плохо.

**Решение:** в `setupMPU6050()` после `i2cBusRecovery()` — если `mpu.begin()` не удался **и** SDA всё ещё в низком уровне, **не пытаться** снова, а сразу перейти в режим «без IMU» (`readsIMU = OFF`, `onOffIMU = OFF`). Это уже реализовано — `mpu.begin()` вернёт `false`, если recovery сработал.

Значит, WDT нужен **только** как страховка от зависания **внутри** `Wire` в процессе работы (не при старте). После WDT-перезагрузки recovery + `mpu.begin()` корректно обработают ситуацию.

## 💎 Итог

| Сценарий | Решение |
| --- | --- |
| Обесточили датчик, шина чистая (NACK) | `failCount` + `readsIMU = OFF` (уже работает) |
| **Обесточили датчик, SDA stuck (паразитное питание)** | **`i2cBusRecovery()` при `failCount >= LIMIT`** |
| **Старт с обесточенным датчиком** | **`i2cBusRecovery()` перед `mpu.begin()`** |
| Recovery не помог (SDA всё ещё LOW) | WDT (перезагрузка) + `mpu.begin()` вернёт `false` → режим «без IMU» |

**Порядок применения:**

1. Перенести `selectScreen = scrKey;` внутрь блока disable (с проверкой экрана).
2. Добавить `i2cBusRecovery()` в `Utilit.h`.
3. Вызвать её в `setupMPU6050()`, `setupBMP085()`, `callbackImuSenser()`, `callbackPressureSenser()`.
4. Протестировать те же три сценария.
5. **Если recovery помогает** — WDT не нужен. Если нет — добавить WDT.
