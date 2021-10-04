#ifndef _PRSCALC_H
#define _PRSCALC_H

//******************************************************************************
//  Заголовочные файлы используемых модулей
//******************************************************************************

#include <BMP085.h>
#include "Incl.h"

//******************************************************************************
//  Секция определения констант
//******************************************************************************
#if _MODULE
  //#define _SERIAL_PR           // Значения PR для вывода в сериал
#endif
//******************************************************************************
//  Секция определения макросов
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
//  Определение глобальных переменных
//******************************************************************************

extern byte readsPRS; //' = 1' PRS читается, ' = 0' PRS не читается
extern byte onOffPRS; //' = 1' PRS  сенсер вкл., ' = 0' PRS сенсер выкл.

extern float temperatureSensC;      //сенсер температура (С˚)
extern float temperatureSensF;      //сенсер температура (F˚)
extern float pressureSensMmHg;      //сенсер давление (mmHg)
extern float pressureSensMillibars; //сенсер давление (millibars)
extern float altitudeSensMeters;    //сенсер ввысота (m)
extern float altitudeSensFeet;      //сенсер ввысота (feet)

extern Menu Trm;

//******************************************************************************
//  Прототипов глобальных функций и объектов
//******************************************************************************

void setupBMP085(void);
void firstPressureSenser(void);
void pressureSenser(void);

//******************************************************************************
//  Прототипов локальных функций и объектов
//******************************************************************************

BMP085 bmp;
void serialPr(void);

//******************************************************************************
//  Описания локальных функций
//******************************************************************************

void setupBMP085()
{
  if (!bmp.begin())
  {
    Trm.printlnStrTrm("- BMP085  not found");
    Trm.messagelnTrm("  |-- Sensor disabled",DELAY_MESSAGE);
    readsPRS = OFF;
    onOffPRS = OFF;
  }
  else
  {
    Trm.messagelnTrm("+ BMP085  initialized",DELAY_MESSAGE);
    readsPRS = ON;
    onOffPRS = ON;
  }
}

/* Функция начальной устанвоки, отключение сверхдискретизации */
void firstPressureSenser()
{
  bmp.setSoftwareOversampling(0); // Отключение сверхдискретизации программного обеспечения
}

void pressureSenser()
{
  temperatureSensC = bmp.readTemperature();         //(экран) TemperatureC окружающей среды
  temperatureSensF = temperatureSensC * 9 / 5 + 32; //(расчет) перевод (С) в (F) emperatureF окружающей среды

  long realPressure = bmp.readPressure();     //давление в (Pa)
  pressureSensMmHg = realPressure / 133.3224; //(экран) MillimetersHg абсолютное давления
  pressureSensMillibars = realPressure / 100; //(расчет) Millibars абсолютное давления

  altitudeSensMeters = bmp.getAltitude(realPressure); //(экран)AltitudeMeters над уровнем морем
  altitudeSensFeet = altitudeSensMeters / 0.3048;     //(расчет) перевод (м) в (футы) AltitudeFeet над уровнем морем

  #ifdef _SERIAL_PR
    serialPr();
  #endif //_SERIAL_PR
}

void serialPr()
{
  _WRITE_TO_SERIAL("*============================================*", );
  _WRITE_TO_SERIAL("| Barometer Senser (bmp180)", );
  _WRITE_TO_SERIAL("|............................................", );
  _WRITE_TO_SERIAL("|  temperature (C): ", temperatureSensC);
  _WRITE_TO_SERIAL("|  temperature (F): ", temperatureSensF);
  _WRITE_TO_SERIAL("|  pressure (mmHg): ", pressureSensMmHg);
  _WRITE_TO_SERIAL("| pressure (mlBar): ", pressureSensMillibars);
  _WRITE_TO_SERIAL("|     altitude (m): ", altitudeSensMeters);
  _WRITE_TO_SERIAL("|    altitude (ft): ", altitudeSensFeet);
  _WRITE_TO_SERIAL("*============================================*", );
}

#endif

//******************************************************************************
//  END OF FILE
//******************************************************************************