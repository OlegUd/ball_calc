#ifndef _IMUCALC_H
#define _IMUCALC_H

//******************************************************************************
//  Заголовочные файлы используемых модулей
//******************************************************************************

#include <MPU6050.h>
#include "Incl.h"

//******************************************************************************
//  Секция определения констант
//******************************************************************************
#if _MODULE
  //#define _SERIAL_IMU      // Значения IMU для вывода в сериал
  //#define _PROCESSING      // Значения IMU для вывода для PROCESSING
#endif
//******************************************************************************
//  Определения макросов
//******************************************************************************
#if _MODULE
  //макрос вывода данных в 'Serial' порт
  #define _WRITE_TO_SERIAL(text, val) \
    {                                 \
      SerialUSB.print(text);          \
      SerialUSB.println(val);         \
    }
#endif
//******************************************************************************
//  Глобальные переменные
//******************************************************************************

extern double timerImu;              //значения времени
extern double complPitch, complRoll; //значение углов с комплементарного фильтра
extern int targetAngle;              //сенсер (˚) вокруг Y (тангажа) 'pitch (X,Z)', умц вверх/вниз
extern int tiltGun;                  //сенсер (˚) вокруг X (крена) 'roll (Y,Z)', завал влево/вправо

//******************************************************************************
//  Прототипы глобальных функций и объектов
//******************************************************************************

extern MPU6050 mpu;

void calculFirstImu(void);
void calculImu(void);

//******************************************************************************
//  Прототипы локальных функций и объектов
//******************************************************************************

int filterKihRoll(int);
int filterKihPitch(int);

//******************************************************************************
//  Описания функций (сначала глобальных, потом локальных)
//******************************************************************************


/* Функция начальной устанвоки для углов */
void calculFirstImu()
{
  Vector accNorm = mpu.readNormalizeAccel();
  double accRoll = atan(accNorm.YAxis / sqrt(accNorm.XAxis * accNorm.XAxis + accNorm.ZAxis * accNorm.ZAxis)) * RAD_TO_DEG;
  double accPitch = atan(accNorm.XAxis / sqrt(accNorm.YAxis * accNorm.YAxis + accNorm.ZAxis * accNorm.ZAxis)) * RAD_TO_DEG;
  complRoll = accRoll;
  complPitch = accPitch;
  timerImu = micros();
}

/* Функция текущего рачета углов */
void calculImu(void)
{
  Vector accNorm = mpu.readNormalizeAccel();
  Vector gyrNorm = mpu.readNormalizeGyro();
  // Calculate delta time (период опроса IMU в сек.)
  double dt = (double)(micros() - timerImu) / 1000000;
  timerImu = micros();
  // Расчет Pitch & Roll от акселя (˚)
  // если atan то выходные значения от  -π/2 to π/2 (radians), которые перводим в градусы (* RAD_TO_DEG)
  double accRoll = atan(accNorm.YAxis / sqrt(accNorm.XAxis * accNorm.XAxis + accNorm.ZAxis * accNorm.ZAxis)) * RAD_TO_DEG;
  double accPitch = atan(accNorm.XAxis / sqrt(accNorm.YAxis * accNorm.YAxis + accNorm.ZAxis * accNorm.ZAxis)) * RAD_TO_DEG;
  
  // Расчет Pitch & Rol в Комплементарном фильтре
  complRoll = 0.96 * (complRoll + gyrNorm.XAxis * dt) + 0.04 * accRoll;    //(˚) вокруг X (крена) 'roll (Y,Z)', завал влево/вправо
  complPitch = 0.7 * (complPitch + gyrNorm.YAxis * dt) + 0.3 * accPitch; //(˚) вокруг Y (тангажа) 'pitch (X,Z)' умц
  #if 1
    tiltGun = int(round(complRoll));
    //tiltGun = filterKihRoll(int(round(complRoll))); // получение угла roll из фильтра - крена винтовки
    targetAngle = int(round(complPitch));
    //targetAngle = filterKihPitch(int(round(complPitch))); // получение угла pitch из фильтра - угла места цели
  #else
    // Можно поменять местами (tiltGun<-complPitch и targetAngle<-complRoll) дает более стабильные значения для умц,
    // возможно, что проблеммы в сенсере или в либе MPU6050
    tiltGun = filterKihPitch(int(round(complPitch)));   // завал
    targetAngle = filterKihRoll(int(round(complRoll))); // умц
  #endif

  #ifdef _SERIAL_IMU //вывод показаний IMU в SerialUSB
    _WRITE_TO_SERIAL("*============================================*", );
    _WRITE_TO_SERIAL("| IMU Senser (MPU6050)", );
    _WRITE_TO_SERIAL("|............................................", );
    _WRITE_TO_SERIAL("|                  delta time (сек): ", dt);
    _WRITE_TO_SERIAL("| tiltGun........крена винтовки (˚): ", tiltGun);
    _WRITE_TO_SERIAL("| complRoll......комплемен. фильтре: ", complRoll);
    _WRITE_TO_SERIAL("| targetAngle...угол места цели (˚): ", targetAngle);
    _WRITE_TO_SERIAL("| complPitch.....комплемен. фильтре: ", complPitch);
    _WRITE_TO_SERIAL("*============================================*", );
  #endif //__SERIAL_IMU

  #ifdef _PROCESSING //передаем значения в 'Complementary_processing.pde', не заменять  'SerialUSB.print' на '_WRITE_TO_SERIAL'
    //сравнение значений из комплементарного и значений после округления
    SerialUSB.print(complPitch);
    SerialUSB.print(":");
    SerialUSB.print(complRoll);
    SerialUSB.print(":");
    SerialUSB.print(targetAngle);
    SerialUSB.print(":");
    SerialUSB.print(tiltGun);
    SerialUSB.print(":");
    //сравнение нормальзованных значений и комплементарного фильтра
    #if 0
        SerialUSB.print(accPitch);
        SerialUSB.print(":");
        SerialUSB.print(accRoll);
        SerialUSB.print(":");
        SerialUSB.print(complPitch);
        SerialUSB.print(":");
        SerialUSB.print(complRoll);
        SerialUSB.print(":");
    #endif
    //с датчиков по осям
    SerialUSB.print(accNorm.XAxis);
    SerialUSB.print(":");
    SerialUSB.print(accNorm.YAxis);
    SerialUSB.print(":");
    SerialUSB.print(accNorm.ZAxis);
    SerialUSB.print(":");
    SerialUSB.print(gyrNorm.XAxis);
    SerialUSB.print(":");
    SerialUSB.print(gyrNorm.YAxis);
    SerialUSB.print(":");
    SerialUSB.print(gyrNorm.ZAxis);
    SerialUSB.println();
  #endif //_PROCESSING
}
#if 0
  /**
   * Не использую. Не получилось использовать одну функцию для фильтрации, двух углов, почему?
   * 
   * https://habr.com/post/325590/
   * Функция рекурсивного фильтра скользящего среднего - конечной импульсной характеристикой (КИХ),
   * оптимизированного для целочисленной арифметики.
   * Длина фильтра, при длине фильтра, равной степеням двойки (2,4,8,16…),
   * можно заменить операцию деления (/) арифметическим сдвигом (>>),
   * операцию остаток от деления (%) — побитовой конъюнкцией (&).
  */
  #define _FILTER_LENGTH 4 // Длина фильтра
  int filterKihRoll(int x)
  {
    static int n;
    static int m[_FILTER_LENGTH];
    static int y;
    y = y + (x - m[n]);
    m[n] = x;
    n = (n + 1) % _FILTER_LENGTH;
    return y /_FILTER_LENGTH;
  }
  int filterKihPitch(int x)
  {
    #if 1
    static int n;
    static int m[_FILTER_LENGTH];
    static int y;
    y = y + (x - m[n]);
    m[n] = x;
    n = (n + 1) % _FILTER_LENGTH;
    return y / _FILTER_LENGTH;

    /**
     * Реализация класического фильтра скользящего среднего - конечной импульсной характеристикой (КИХ)
     * Результат фильтрации такого фильтра, есть среднее арифметическое последних N отсчетов входного сигнала.
     */
    #else
      static int m[_FILTER_LENGTH];
      static int n;
      m[n] = x;
      n = (n + 1) % _FILTER_LENGTH;
      x = 0;
      for (int j = 0; j < _FILTER_LENGTH; j++)
      {
        x = x + m[j];
      }
      return (x / _FILTER_LENGTH);
    #endif
  }
#endif

#endif

//******************************************************************************
//  END OF FILE
//******************************************************************************