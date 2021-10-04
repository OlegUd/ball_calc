#ifndef _IMUCALIB_H // Блокируем повторное включение этого модуля
#define _IMUCALIB_H

//******************************************************************************
//  Заголовочные файлы используемых модулей
//******************************************************************************

#include <MPU6050.h>
#include <Menu.h>
#include "Incl.h"

//******************************************************************************
//  Секция определения констант
//******************************************************************************
#if _MODULE
  #define ON 1                // Включено
  #define OFF 0               // Выключено
  #define DELAY_REQUEST 3000  // Длительность отображения запроса  на дисплее
  #define DELAY_MESSAGE 500   // Длительность отображения сообщения на дисплее
  #define DELAY_BLINK_ON 500  // Длительность отображения мигающего символа
  #define DELAY_BLINK_OFF 250 // Длительность отсутствия мигающего символа

  #define _CALIB //Калибровать и выводить значения акселя/гиро при запуске
  #define _TIMER_CALIB  // Калибровка времени выполнения расчета
  #define _IMIT_CALIB   // Калибровка имитация
  #define _SERIAL_CALIB // Значения Калибровки для вывода в сериал

//******************************************************************************
//  Определения макросов
//******************************************************************************

  // Вывод данных в 'Serial' порт
  #define _WRITE_TO_SERIAL(text, val) \
    {                                 \
      SerialUSB.print(text);          \
      SerialUSB.println(val);         \
    }
#endif
//******************************************************************************
//  Глобальные переменные
//******************************************************************************

extern byte readsIMU;
extern byte onOffIMU;

//******************************************************************************
//  Прототипы глобальных функций и объекты
//******************************************************************************

extern Menu Trm;
MPU6050 mpu;

void setupMPU6050(void);
void calibrateOrImitat(void);
void calibrateImu(void);
void delay_ms(unsigned long myDelay);

//******************************************************************************
//  Прототипы локальных функций и объектов
//******************************************************************************

void defaultSettingImu();
void calibratRequest(int pin);
void readingImu(void);
void meanSensorsImu(void);
void offsetSensorsImu(void);
void resultImu(void);
void imitatImu(void);

//******************************************************************************
// Локальные переменные
//******************************************************************************

//Эти 3 переменные, для точной настройки калибровки (выставленны оптимально)
static int16_t buffersize = 500; // (500) Размер буфера
static int16_t acel_deadzone = 8; // (8) Допустимая погрешноть Acelerometer (от 1-8)
static int16_t giro_deadzone = 1; // (1) Допустимая погрешноть Giro (от 1-8)
//--
static int16_t state = 0;
static int16_t mean_ax, mean_ay, mean_az, mean_gx, mean_gy, mean_gz;
static int16_t ax_offset, ay_offset, az_offset, gx_offset, gy_offset, gz_offset;
#ifdef _TIMER_CALIB
  static  double timer = micros(); // Начало отсчета времени калибровки
#endif // _TIMER_CALIB

//******************************************************************************
//  Описания функций (сначала глобальных, потом локальных)
//******************************************************************************

/* Функция установки MPU6050 */
void setupMPU6050()
{
  if (!mpu.begin()) //(MPU6050_SCALE_1000DPS, MPU6050_RANGE_2G, MPU6050_ADDRESS)
  { // если гироскоп и акселерометр не инициализацируется, то:
    readsIMU = OFF;
    onOffIMU = OFF;
    Trm.messagelnTrm("- MPU6050 not found", DELAY_MESSAGE);
    Trm.messagelnTrm("  |-- Sensor disabled", DELAY_MESSAGE);
  }
  else
  {
    readsIMU = ON;
    onOffIMU = ON;
    Trm.messagelnTrm("+ MPU6050 initialized", DELAY_MESSAGE);
    #ifdef _CALIB //Калибровать и выводить значения акселя/гиро при запуске
      calibratRequest(pBc);// Использую pBc, плохой контакт у  Use, в дельнейшем заменить на Use
    #endif
  }
}

/* Функция запрос на калибровку, вывод значений калибровки*/
void calibratRequest(int pin)
{
  byte enableCalibrat = OFF;
  Trm.messagelnTrm("  |-- Calibrate?", DELAY_MESSAGE);
  //Приглашениее на калибровку, мигающая '>' в начале следующей строки
  for (byte i = 3; i > 0; i--)
  {
    Trm.messageTrm("  > Press Use!", DELAY_BLINK_ON);
    Trm.messageTrm("", DELAY_BLINK_OFF);
    // Если подтверждаем, то калибруем
    if (!digitalRead(pin))
    {
      enableCalibrat = ON;
      break;
    }
    enableCalibrat = OFF;
  }
  // Выбор на вывод или калибруем
  switch (enableCalibrat)
  {
  case OFF: // Или не калибруем
    defaultSettingImu(); // Загрузка значений по умолчанию
    Trm.messagelnTrm("  |-- Load defaults", DELAY_MESSAGE);
    //Trm.messageTrm("Loading continues...", DELAY_MESSAGE);
    readingImu(); // Вывод значений калибровки
    while (digitalRead(pinBc)); // Пауза до нажатия
    break;
  case ON: // Или калибруем
    calibrateOrImitat();
    break;
  }
}

/* Функция выбора  калибровки или симуляции*/
void calibrateOrImitat()
{
  #ifdef _IMIT_CALIB
    imitatImu();
  #else
    calibrateImu();
  #endif
  // Вывод сокращенных значений калибровки, для подробного разлочить в 'calibrateImu()' строку с 'resultImu();'
  readingImu(); 
  while (digitalRead(pinBc)); // Пауза до нажатия
}

/* Функция установки значений по умолчанию MPU6050 */
void defaultSettingImu()
{
  static int16_t axManual = 792;
  static int16_t ayManual = 587;
  static int16_t azManual = 867;
  static int16_t gxManual = 71;
  static int16_t gyManual = -22;
  static int16_t gzManual = -23;
  mpu.setAccelOffsetX(axManual);
  mpu.setAccelOffsetY(ayManual);
  mpu.setAccelOffsetZ(azManual);
  mpu.setGyroOffsetX(gxManual);
  mpu.setGyroOffsetY(gyManual);
  mpu.setGyroOffsetZ(gzManual);
}

/* Функция чтения MPU6050 */
void readingImu()
{
  #ifdef _SERIAL_CALIB
    //Вывод в сериал
    _WRITE_TO_SERIAL("*===============================================*", );
    _WRITE_TO_SERIAL("| Установки Accel/Gyro_Offset MPU6050 ", );
    _WRITE_TO_SERIAL("*===============================================*", );
    _WRITE_TO_SERIAL("| AccelOffsetX: ", mpu.getAccelOffsetX());
    _WRITE_TO_SERIAL("|      OffsetY: ", mpu.getAccelOffsetY());
    _WRITE_TO_SERIAL("|      OffsetZ: ", mpu.getAccelOffsetZ());
    _WRITE_TO_SERIAL("|................................................", );
    _WRITE_TO_SERIAL("|  GyroOffsetX: ", mpu.getGyroOffsetX());
    _WRITE_TO_SERIAL("|      OffsetY: ", mpu.getGyroOffsetY());
    _WRITE_TO_SERIAL("|      OffsetZ: ", mpu.getGyroOffsetZ());
    _WRITE_TO_SERIAL("*===============================================*", );
  #endif // _SERIAL_CALIB

  //Вывод смещений на oled
  Trm.clearTrm();
  Trm.printlnStrTrm("Reading MPU6050");
  Trm.printlnStrTrm("---------------------"); //
  Trm.messagelnStrIntTrm("AccelOffsetX: ", mpu.getAccelOffsetX());
  Trm.messagelnStrIntTrm("     OffsetY: ", mpu.getAccelOffsetY());
  Trm.messagelnStrIntTrm("     OffsetZ: ", mpu.getAccelOffsetZ());
  Trm.messagelnStrIntTrm(" GyroOffsetX: ", mpu.getGyroOffsetX());
  Trm.messagelnStrIntTrm("     OffsetY: ", mpu.getGyroOffsetY());
  Trm.messagelnStrIntTrm("     OffsetZ: ", mpu.getGyroOffsetZ());

}

/* Автокалибровка акселя и гиро, расчитывает смещение углов и запись их в регистры MPU6050 */
void calibrateImu()
{
  // Инициализация экрана в отображение для терминала
  Trm.beginCalibrtnTrm();

  #ifdef _SERIAL_CALIB
    SerialUSB.println("Калибровка...");
    SerialUSB.println("[1] Обнуление MPU...");
  #endif // _SERIAL_CALIB

  //Подготовка калибровки
  Trm.printlnStrTrm("MPU6050 calibration");
  Trm.printlnStrTrm("---------------------");
  //[1] Обнуление MPU
  // Сброс установок смещения
  mpu.setAccelOffsetX(0);
  mpu.setAccelOffsetY(0);
  mpu.setAccelOffsetZ(0);
  mpu.setGyroOffsetX(0);
  mpu.setGyroOffsetY(0);
  mpu.setGyroOffsetZ(0);
  // Вывод обнуления в терминал
  Trm.messagelnTrm("Zeroing sensors", DELAY_MESSAGE);
  Trm.messagelnTrm(" |-- done", DELAY_MESSAGE);

  if (state == 0)
  {
  #ifdef _SERIAL_CALIB
      SerialUSB.println("[2] Чтение MPU в первый раз...");
  #endif // _SERIAL_CALIB
    //[2] Чтение MPU в первый раз
    Trm.messagelnTrm("Reading sensors", DELAY_MESSAGE);
    meanSensorsImu();
    Trm.messagelnTrm(" |-- done", DELAY_MESSAGE);
    state++;
  }

  if (state == 1)
  {
  #ifdef _SERIAL_CALIB
      SerialUSB.println("[3] Вычисление смещения и средних значений...");
  #endif // _SERIAL_CALIB

    //[3] Вычисление смещения и средних значений
    Trm.messagelnTrm("Calculating", DELAY_MESSAGE);
    offsetSensorsImu();
    state++;
  }
  
  if (state == 2)
  {
    meanSensorsImu();

  // Подтверждение каллибровки
  #ifdef _SERIAL_CALIB
      SerialUSB.println("[4] Финиш!");
  #endif // _SERIAL_CALIB
  //[4] Финиш
  Trm.messageTrm("", 1);//затраем прогрессБар
  Trm.messagelnTrm("[--- The finish! ---]", DELAY_REQUEST);

  //[5] вывод подробного результата калибровки
  //resultImu();
  }
  state = 0;
}

/* Функция расчета средних значений для гиро и акселя */
void meanSensorsImu()
{
  long i = 0, buff_ax = 0, buff_ay = 0, buff_az = 0, buff_gx = 0, buff_gy = 0, buff_gz = 0;
  while (i < (buffersize + 101))
  {
    // Чтение raw данных accel/gyro
    Vector accRaw = mpu.readRawAccel();
    Vector gyrRaw = mpu.readRawGyro();

    if (i > 100 && i <= (buffersize + 100))
    { // Первые 100 измерений отброшенны
      buff_ax = buff_ax + accRaw.XAxis;
      buff_ay = buff_ay + accRaw.YAxis;
      buff_az = buff_az + accRaw.ZAxis;
      buff_gx = buff_gx + gyrRaw.XAxis;
      buff_gy = buff_gy + gyrRaw.YAxis;
      buff_gz = buff_gz + gyrRaw.ZAxis;
    }
    if (i == (buffersize + 100))
    {
      mean_ax = buff_ax / buffersize;
      mean_ay = buff_ay / buffersize;
      mean_az = buff_az / buffersize;
      mean_gx = buff_gx / buffersize;
      mean_gy = buff_gy / buffersize;
      mean_gz = buff_gz / buffersize;
    }
    i++;
    delay_ms(2); // Задержка, чтобы повторно не получать этих же значений
  }
}

/* Функция расчет и установка смещений для гиро и акселя */
void offsetSensorsImu()
{
  ax_offset = -mean_ax / 8;
  ay_offset = -mean_ay / 8;
  az_offset = (16384 - mean_az) / 8;

  gx_offset = -mean_gx / 8;
  gy_offset = -mean_gy / 8;
  gz_offset = -mean_gz / 8;

  int counterReady = 0; // Счетчик циклов до значения ready == 63(0b111111)
  while (1)
  {
    int ready = 0;

    mpu.setAccelOffsetX(ax_offset);
    mpu.setAccelOffsetY(ay_offset);
    mpu.setAccelOffsetZ(az_offset);

    mpu.setGyroOffsetX(gx_offset);
    mpu.setGyroOffsetY(gy_offset);
    mpu.setGyroOffsetZ(gz_offset);

    meanSensorsImu();

    if (abs(mean_ax) <= acel_deadzone)
      ready |= 1;
    else
      ax_offset = ax_offset - mean_ax / acel_deadzone;
    if (abs(mean_ay) <= acel_deadzone)
      ready |= 0b10;
    else
      ay_offset = ay_offset - mean_ay / acel_deadzone;
    if (abs(16384 - mean_az) <= acel_deadzone)
      ready |= 0b100;
    else
      az_offset = az_offset + (16384 - mean_az) / acel_deadzone;
    if (abs(mean_gx) <= giro_deadzone)
      ready |= 0b1000;
    else
      gx_offset = gx_offset - mean_gx / (giro_deadzone + 1);
    if (abs(mean_gy) <= giro_deadzone)
      ready |= 0b10000;
    else
      gy_offset = gy_offset - mean_gy / (giro_deadzone + 1);
    if (abs(mean_gz) <= giro_deadzone)
      ready |= 0b100000;
    else
      gz_offset = gz_offset - mean_gz / (giro_deadzone + 1);

    if (ready == 0b111111)
      break; // при достижении выходим

    // Вывод в сериал
    #ifdef _SERIAL_CALIB
        SerialUSB.print(counterReady);
        _WRITE_TO_SERIAL(" ... ", ready);
    #endif
    Trm.progressBar(counterReady);
    //_WRITE_TO_SERIAL("counterReady: ", counterReady);
    counterReady++;
  }
}

/* Функция вывода результата после расчета калибровки в сериал и терминал */
void resultImu()
{
  //[5] вывод результата в сериал
  #ifdef _SERIAL_CALIB
      _WRITE_TO_SERIAL("[5] ============================================*", );
      _WRITE_TO_SERIAL("| Настройка калибровки ", );
      _WRITE_TO_SERIAL("*===============================================*", );
  #ifdef _TIMER_CALIB
      double timeCalib = (double)(micros() - timer) / 1000000; // Время затраченное времна калибровку в сек.
      _WRITE_TO_SERIAL("|      timeCalib(сек.): ", timeCalib);
  #endif // _TIMER_CALIB
      _WRITE_TO_SERIAL("|    buffersize: ", buffersize);
      _WRITE_TO_SERIAL("| acel_deadzone: ", acel_deadzone);
      _WRITE_TO_SERIAL("| giro_deadzone: ", giro_deadzone);
      _WRITE_TO_SERIAL("*===============================================*", );
      _WRITE_TO_SERIAL("| Смещения MPU6050 ", );
      _WRITE_TO_SERIAL("*===============================================*", );
      _WRITE_TO_SERIAL("| AccelOffsetX: ", mpu.getAccelOffsetX());
      _WRITE_TO_SERIAL("|      OffsetY: ", mpu.getAccelOffsetY());
      _WRITE_TO_SERIAL("|      OffsetZ: ", mpu.getAccelOffsetZ());
      _WRITE_TO_SERIAL("|................................................", );
      _WRITE_TO_SERIAL("|  GyroOffsetX: ", mpu.getGyroOffsetX());
      _WRITE_TO_SERIAL("|      OffsetY: ", mpu.getGyroOffsetY());
      _WRITE_TO_SERIAL("|      OffsetZ: ", mpu.getGyroOffsetZ());
      _WRITE_TO_SERIAL("*===============================================*", );
      _WRITE_TO_SERIAL("| Средние значения MPU6050 ", );
      _WRITE_TO_SERIAL("*===============================================*", );
      _WRITE_TO_SERIAL("|   AccelMeanX: ", mean_ax);
      _WRITE_TO_SERIAL("|        MeanY: ", mean_ay);
      _WRITE_TO_SERIAL("|        MeanZ: ", mean_az);
      _WRITE_TO_SERIAL("|................................................", );
      _WRITE_TO_SERIAL("|    GyroMeanX: ", mean_gx);
      _WRITE_TO_SERIAL("|        MeanY: ", mean_gy);
      _WRITE_TO_SERIAL("|        MeanZ: ", mean_gz);
      _WRITE_TO_SERIAL("*===============================================*", );
      _WRITE_TO_SERIAL("| Эталонные значения:", );
      _WRITE_TO_SERIAL("| acelX   acelY   acelZ   giroX   giroY   giroZ", );
      _WRITE_TO_SERIAL("| 0       0       16384   0       0       0", );
      _WRITE_TO_SERIAL("*===============================================*", );
  #endif // _SERIAL_CALIB

    //[5] вывод результата в терминал
    Trm.clearTrm();
    Trm.messagelnStrIntTrm("AccelOffsetX: ", mpu.getAccelOffsetX());
    Trm.messagelnStrIntTrm("     OffsetY: ", mpu.getAccelOffsetY());
    Trm.messagelnStrIntTrm("     OffsetZ: ", mpu.getAccelOffsetZ());
    Trm.messagelnStrIntTrm(" GyroOffsetX: ", mpu.getGyroOffsetX());
    Trm.messagelnStrIntTrm("     OffsetY: ", mpu.getGyroOffsetY());
    Trm.messagelnStrIntTrm("     OffsetZ: ", mpu.getGyroOffsetZ());
    Trm.printlnStrTrm("---------------------");
    Trm.messageStrIntTrm("", mean_ax);
    Trm.messageStrIntTrm(" ", mean_ay);
    Trm.messageStrIntTrm(" ", mean_az);
    Trm.messageStrIntTrm(" ", mean_gx);
    Trm.messageStrIntTrm(" ", mean_gy);
    Trm.messagelnStrIntTrm(" ", mean_gz);
}

/* Функция заглушки-имитация калибровки */
void imitatImu()
{
  #ifdef _SERIAL_CALIB
    SerialUSB.println("Имитация калибровки...");
  #endif
  // Инициализация экрана в отображение для терминала
  Trm.beginCalibrtnTrm();
  //Подготовка калибровки
  Trm.printlnStrTrm("MPU imitCalibration");
  Trm.messagelnTrm("---------------------", DELAY_MESSAGE);
  //[1] Обнуление MPU
  Trm.messagelnTrm("Zeroing sensors", DELAY_MESSAGE);
  Trm.messagelnTrm(" |-- done", DELAY_MESSAGE); //вывод в начало строки
  //[2] Чтение MPU в первый раз
  Trm.messagelnTrm("Reading sensors", DELAY_MESSAGE);
  Trm.messagelnTrm(" |-- done", DELAY_MESSAGE); //вывод в начало строки
  //[3] Вычисление смещения и средних значений
  Trm.messagelnTrm("Calculating", DELAY_MESSAGE);
  int counter = 0;
  while (1)
  {
    Trm.progressBar(counter);
    delay_ms(5);
    if (counter == 84)
    {
      counter = 0;
      break;
    }
    //_WRITE_TO_SERIAL("counter: ", counter);
    counter++;
  }
  //[4] Финиш
  Trm.messageTrm("", 1);//затраем прогрессБар
  Trm.messagelnTrm("[--- The finish! ---]", DELAY_MESSAGE);
}

#endif

//******************************************************************************
//  END OF FILE
//******************************************************************************