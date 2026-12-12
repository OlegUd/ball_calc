//******************************************************************************
//  Заголовочные файлы используемых модулей
//******************************************************************************


#include <Arduino.h>
//#include "main.h"
#include "PinBc.h"
#include "Screens.h"
#include "Utilit.h"
#include "PRScalc.h"
#include "CalcBC.h"
#include "IMUcalib.h"
#include "IMUcalc.h"
#include "Incl.h"

//******************************************************************************
//  Не изменять! Очередность '#define _TIMECRITICAL' и '#include <TaskScheduler.h>'
//******************************************************************************

//#define _TIMECRITICAL // Включить отслеживания выполнения задач +

#ifdef _TIMECRITICAL
/*`_TASK_TIMECRITICAL` - отслеживание выполняемости задач (успевают ли?) дифайн из `TaskScheduler.h`,
не путать с `TASK_TIME_TIMECRITICAL` из `#define TASK_TIME_TIMECRITICAL 2000`*/
#define _TASK_TIMECRITICAL
#endif //_TIMECRITICAL

#include <TaskScheduler.h>

//******************************************************************************
//  Секция определения констант
//******************************************************************************
#define TASK_TIME_IMU 15            // Время опроса IMU
#define TASK_TIME_DISPLAY 90        // Время опроса дисплея
#define TASK_TIME_PRS 1000          // 3000 //Время опроса барометра
#define TASK_TIME_TIMECRITICAL 2000 // Время опроса выполнения задач
//******************************************************************************
//  Секция определения макросов
//******************************************************************************

//******************************************************************************
//  Глобальные переменные
//******************************************************************************

//<-- флаг активности
byte batteryCharge = 5; // Зарадяка батереи от 0 до 10 (0% до 100%)

byte readsIMU = 1; //' = 1' MPU читается, ' = 0' MPU не читается
byte readsPRS = 1; //' = 1' PRS читается, ' = 0' PRS не читается

byte onOffPRS = 1; //' = 1' PRS  сенсер вкл., ' = 0' PRS сенсер выкл.
byte onOffIMU = 1; //' = 1' сенсер вкл., ' = 0' сенсер выкл.

byte scopMilMoa = 1;     //' = 1' вкл. расчет в MiL, ' = 0' выкл. расчет в MOA
byte scopClickOnOff = 0; //' = 1' вкл. расчет кликов, ' = 0' выкл. расчет кликов
byte demoWindTarget = 0; //'demoWindTarget = 0' показ данных для ветера, 'demoWindTarget = 1' показ данных для цели
byte demoRangeSize = 0;  //'demoRangeSize = 0' показ  цели (высотой sizeTarget) в ml/moa на дальности при 'demoRangeSize = 1' и показ  дальности в метрах

//<-- значения полученные расчетом БК
float correcVert_ml = 0.0;
float correcHoriz_ml = 0.0;

//<-- значения для расчета БК
float range = 360;       // Key дальность 360
float dirWind = 8;       // Key ветр направление 8
float spWind = 2;        // Key ветр скорость 2
float dirTarget = 10;    // Key цель направление 10
int spTarget = 4;        // Key цель скорость 4
float mlTarget = 5.0;    // Key цель в милах 5.0
int twist = 320;         // Rifle твист 320
int muzzleV = 803;       // Rifle начальная скорость пули 803
int rangeZero = 100;     // Rifle нуль пристрелки 100
int scopH = 46;          // Rifle высота установки опт. прицела 46
int sizeTarget = 100;    // Scope цель размер 100 см
float scopClick = 1;     // Scope цена клика опт. прицела
float caliber = 7.82;    // Bullet калибр
float bc1 = 0.49;        // Bullet БК1 0.44
float bulWeight = 11.34; // Bullet вес пули 11.34
float bulLength = 32.54; // Bullet длина пули 32.54

//<-- значения для PRS вручную
int temperatureManC = 15;   // вручную температура (С˚)
int pressureManMmHg = 750;  // вручную давление (mmHg)
int altitudeManMeter = 112; // вручную высота (m)

//<-- значения для PRS сенсер
float temperatureSensC;      // сенсер температура (С˚)
float temperatureSensF;      // сенсер температура (F˚)
float pressureSensMmHg;      // сенсер давление (mmHg)
float pressureSensMillibars; // сенсер давление (millibars)
float altitudeSensMeters;    // сенсер ввысота (m)
float altitudeSensFeet;      // сенсер ввысота (feet)

//<-- значение для IMU
double timerImu;              // значения времени
double complPitch, complRoll; // значение углов с комплементарного фильтра
int targetAngle;              //(˚), сенсер, умц вверх/вниз
int tiltGun;                  //(˚), сенсер, крен влево/вправо
int tiltCritic = 2;           //(˚) критичный крен винтовки
int targetAngleManual = 0;    //(˚), вручную, умц

//******************************************************************************
//  Прототипы локальных функций и объектов
//******************************************************************************

Scheduler events;

void TaskScheduler(void);
//void callbackScanButton(void);//в дальнейшем определить для Button
void callbackOutputDisplay(void);
void callbackPressureSenser(void);
void callbackImuSenser(void);
bool callbackCalibrateImu(void);
void callbacktaskTimeCritical();

//******************************************************************************
//  Задачи 'TaskScheduler'
//******************************************************************************
Task taskImuSenser(
    TASK_TIME_IMU, TASK_FOREVER,
    &callbackImuSenser); // опрос гиро и акселя и расчета значений углов - в
                         // примере рекомендуют 10 мс
Task taskOutputDisplay(
    TASK_TIME_DISPLAY, TASK_FOREVER,
    &callbackOutputDisplay); // вывода на дисплей c бесконечным повторением
Task taskBarometerSenser(
    TASK_TIME_PRS, TASK_FOREVER,
    &callbackPressureSenser); // обновления с барометра 2 раза в мин и
                              // бесконечным повторением

#ifdef _TIMECRITICAL // не смещать вверх, не увидит задачи для анализа
Task taskTimeCritical(TASK_TIME_TIMECRITICAL, TASK_FOREVER,
                      &callbacktaskTimeCritical); // отслеживание задач
void callbacktaskTimeCritical()
{
  _WRITE_TO_SERIAL("*===============================================*", );
  _WRITE_TO_SERIAL("| Отслеживанием временных интервалов задач", );
  _WRITE_TO_SERIAL("*===============================================*", );
  _WRITE_TO_SERIAL("| getOverrun:", );
  _WRITE_TO_SERIAL("| - если (+), то выполняется точно в срок;", );
  _WRITE_TO_SERIAL("| - если (-), то не успевает в срок.", );
  _WRITE_TO_SERIAL("|................................................", );
  _WRITE_TO_SERIAL("| taskImuSenser        = ", taskImuSenser.getOverrun());
  _WRITE_TO_SERIAL("| taskOutputDisplay    = ", taskOutputDisplay.getOverrun());
  _WRITE_TO_SERIAL("| taskBarometerSenser  = ",
                   taskBarometerSenser.getOverrun());
  _WRITE_TO_SERIAL("*===============================================*", );
  _WRITE_TO_SERIAL("| getStartDelay:", );
  _WRITE_TO_SERIAL("| - если (0), то выполняется точно в срок;", );
  _WRITE_TO_SERIAL("| - если (миллисекунд), отставание от расписания.", );
  _WRITE_TO_SERIAL("|................................................", );
  _WRITE_TO_SERIAL("| taskImuSenser        = ", taskImuSenser.getStartDelay());
  _WRITE_TO_SERIAL("| taskOutputDisplay    = ",
                   taskOutputDisplay.getStartDelay());
  _WRITE_TO_SERIAL("| taskBarometerSenser  = ",
                   taskBarometerSenser.getStartDelay());
  _WRITE_TO_SERIAL("*===============================================*", );
}
#endif //_TIMECRITICAL

//******************************************************************************
//  'Callback' функции
//******************************************************************************

void callbackOutputDisplay() { outputDisplay(); }
void callbackImuSenser()
{
#ifdef _SERIAL_IMU_TIMER
  double timer = micros();
#endif

  if (mpu.fastRegister8(MPU6050_REG_WHO_AM_I) != 0x68) // если не доступен
  {
    taskImuSenser.disable();
    onOffIMU = OFF;
    _WRITE_TO_SERIAL("Задача IMU отключена", );
  }
  else
  {
    if (taskImuSenser.isFirstIteration())
    {
      calculFirstImu();
#ifdef _SERIAL_IMU_TIMER
      _WRITE_TO_SERIAL_DBL(
          (double)(micros() - timer) / 1000, 3,
          " <= (mlsec) taskImuSenser.isFirstIteration"); // 2.01
#endif                                                   //_SERIAL_IMU_TIMER
    }
    calculImu();
#ifdef _SERIAL_IMU_TIMER
    _WRITE_TO_SERIAL_DBL((double)(micros() - timer) / 1000, 3,
                         " <= (mlsec) callbackImuSenser"); // 3.03 - 3.05
#endif                                                     //_SERIAL_IMU_TIMER
  }
}

bool callbackCalibrateImu()
{
  bool imuWasEnabled = taskImuSenser.isEnabled();
  bool prsWasEnabled = taskBarometerSenser.isEnabled();

  taskImuSenser.disable();
  taskBarometerSenser.disable();

  // Калибровка (имитация исключена из кода)
  calibrateImu();

  // Восстановить только те задачи, что были активны И датчик доступен
  if (imuWasEnabled && readsIMU == ON)
    taskImuSenser.enable();
  if (prsWasEnabled && readsPRS == ON)
    taskBarometerSenser.enable();

  _WRITE_TO_SERIAL("Задачи IMU (state): ", taskImuSenser.isEnabled());
  _WRITE_TO_SERIAL("Задачи PRS (state): ", taskBarometerSenser.isEnabled());

  return (readsIMU == ON);
}

void callbackPressureSenser()
{
#ifdef _SERIAL_PR_TIMER
  double timer = micros();
#endif

  if (bmp.fastRegister8(BMP085_REG_CHIP_ID) != 0x55) // если не доступен
  {
    taskBarometerSenser.disable();
    onOffPRS = OFF;
    // добавить флагPRS отключения
    _WRITE_TO_SERIAL("Задача PRS отключена", );
  }
  else
  {
    // по флагPRS отключения запустить задачу
    // флагPRS поднять
    if (taskBarometerSenser.isFirstIteration())
    {
      firstPressureSenser();
#ifdef _SERIAL_PR_TIMER
      _WRITE_TO_SERIAL_DBL((double)(micros() - timer) / 1000, 3,
                           " <= (mlsec) firstPressureSenser"); // 0.52
#endif                                                         // _SERIAL_PR_TIMER
    }
    pressureSenser();
#ifdef _SERIAL_PR_TIMER
    _WRITE_TO_SERIAL_DBL((double)(micros() - timer) / 1000, 3,
                         " <= (mlsec) pressureSenser"); // 26.00 - 28.00
#endif                                                  // _SERIAL_PR_TIMER
  }
}

//******************************************************************************
//  Инициализация задач 'TaskScheduler'
//******************************************************************************

void TaskScheduler()
{
  // Инициализируем
  events.init();
  events.addTask(taskImuSenser);
  events.addTask(taskOutputDisplay);
  events.addTask(taskBarometerSenser);
  // Добавляем
  taskOutputDisplay.enable();
  // Если во время setup инициализировались IMU и PRS, то активируем
  if (readsIMU == ON)
  {
    taskImuSenser.enable();
  }
  if (readsPRS == ON)
  {
    taskBarometerSenser.enable();
  }
// Для _TIMECRITICAL
#ifdef _TIMECRITICAL
  events.addTask(taskTimeCritical);
  taskTimeCritical.enable();
#endif //_TIMECRITICAL
}

//******************************************************************************
//  Установки (setup)
//******************************************************************************

void setup()
{
  SerialUSB.begin(230400);
  setupTrm();
  setupButton();
  setupBMP085();
  setupMPU6050();
  TaskScheduler();

  Trm.printlnStrTrm(""); // пустая строка для отделить нажатия мигабщей "> Press Use!"

  // Загрузка завершена. Ожидание Use для входа в screenKey.
  while (digitalRead(pUse))
  {
    Trm.messageTrm("     Press Use!", DELAY_BLINK_ON);
    Trm.messageTrm("", DELAY_BLINK_OFF);
    delay_ms(10); // антидребезг
  }
  while (!digitalRead(pUse))
  {
    delay_ms(10); // ждём отпускания, чтобы нажатие не «проскочило» в screenKey
  }
}

//******************************************************************************
//  Основной цикл (loop)
//******************************************************************************

void loop() { events.execute(); }

//******************************************************************************
//  END OF FILE
//******************************************************************************