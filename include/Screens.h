#ifndef _SCREENS_H
#define _SCREENS_H

//******************************************************************************
//  Заголовочные файлы используемых модулей
//******************************************************************************

#include <Menu.h>
#include <icns.h>
#include <TaskScheduler.h>
#include "Incl.h"
#include "IMUcalib.h"

//******************************************************************************
//  Секция определения констант
//******************************************************************************

#if _MODULE
#define ON 1     // Включено
#define OFF 0    // Выключено
#define WIND 0   // Соответствие направлению для ветра
#define TARGET 1 // Соответствие направлению для цели
#define SIZE 0   // Соответствие размеру цели в милах
#define RANGE 1  // Соответствие дальности до цели
#endif

//******************************************************************************
//  Определения макросов
//******************************************************************************

#if _MODULE
// макрос вывода данных в 'Serial' порт
#define _WRITE_TO_SERIAL(text, val) \
  {                                 \
    SerialUSB.print(text);          \
    SerialUSB.println(val);         \
  }
#endif

//******************************************************************************
//  Глобальные переменные
//******************************************************************************

//<-- флаг активности
extern byte batteryCharge;  // Зарадяка батереи от 0 до 10 (0% до 100%)
extern byte readsIMU;       //' = 1' MPU читается, ' = 0' MPU не читается
extern byte readsPRS;       //' = 1' PRS читается, ' = 0' PRS не читается
extern byte onOffPRS;       //' = 1' PRS  сенсер вкл., ' = 0' PRS сенсер выкл.
extern byte onOffIMU;       //' = 1' сенсер вкл., ' = 0' сенсер выкл.
extern byte demoWindTarget; //'demoWindTarget = 0' показ данных для ветера, 'demoWindTarget = 1' показ данных для цели
extern byte demoRangeSize;  //'demoRangeSize = 0' показ данных для цели в милах, 'demoRangeSize = 1' показ данных для дальности,

//<-- значения полученные расчетом БК
extern float correcVert_ml;
extern float correcHoriz_ml;

//<-- значения для расчета БК
extern float range;     // Key дальность 360
extern float dirWind;   // Key ветр направление 8
extern float spWind;    // Key ветр скорость 2
extern float dirTarget; // Key цель направление 10
extern int spTarget;    // Key цель скорость 4
extern float mlTarget;  // Key цель в милах 5.0
extern int twist;       // Rifle твист 320
extern int muzzleV;     // Rifle начальная скорость пули 803
extern int rangeZero;   // Rifle нуль пристрелки 100
extern int scopH;       // Rifle высота установки опт. прицела 46
extern int sizeTarget;  // Scope цель размер 100 см
extern float scopClick; // Scope цена клика опт. прицела
extern float caliber;   // Bullet калибр
extern float bc1;       // Bullet БК1 0.44
extern float bulWeight; // Bullet вес пули 11.34
extern float bulLength; // Bullet длина пули 32.54

//<-- значения для PRS вручную
extern int temperatureManC;  // вручную температура (С˚)
extern int pressureManMmHg;  // вручную давление (mmHg)
extern int altitudeManMeter; // вручную высота (m)

//<-- значения для PRS сенсер
extern float temperatureSensC;   // сенсер температура (С˚)
extern float pressureSensMmHg;   // сенсер давление (mmHg)
extern float altitudeSensMeters; // сенсер ввысота (m)

//<-- значение для IMU
extern int targetAngle;       //(˚), сенсер, умц вверх/вниз
extern int tiltGun;           //(˚), сенсер, крен влево/вправо
extern int tiltCritic;        //(˚), критичный крен винтовки
extern int targetAngleManual; //(˚), вручную, умц

//******************************************************************************
//  Прототипы глобальных функций и объекты
//******************************************************************************

extern void calculBc(void);
extern bool callbackCalibrateImu(void);
void setupTrm(void);
void screenInfoBc(void);
void outputDisplay(void);

//******************************************************************************
//  Прототипы локальных функций и объектов
//******************************************************************************

Menu Trm;
Menu Key;
Menu Setup;
Menu Envirn;
Menu Scope;
Menu Rifle;
Menu Bullet;
Menu Motion;
Menu SetImu;

void screenKey();
void screenSetup();
void messagelnTrm(const char *str);
void screenEnvirn(); // Environment
void screenRifle();
void screenBullet();
void screenMotion();
void screenScope();
void screenSetImu();

//******************************************************************************
// Локальные переменные
//******************************************************************************

static enum screen
{ //<-- флаги управления отображением экрана
  scrKey = 0,
  scrSetup = 1,
  scrEnvirn = 2,
  scrRifle = 3,
  scrBullet = 4,
  scrScope = 5,
  scrMotion = 6,
  calculBC = 7,
  scrSetImu = 8
} selectScreen;

extern byte scopMilMoa;     //' = 1' вкл. расчет в MiL, ' = 0' выкл. расчет в MOA
extern byte scopClickOnOff; //' = 1' вкл. расчет кликов, ' = 0' выкл. расчет кликов

#if 0
static enum scop {
  click_mil = 0,
  click_moa = 1,
  click_on = 2,
  click_off = 3
} statusScop;
#endif

//******************************************************************************
//  Описания функций (сначала глобальных, потом локальных)
//******************************************************************************

void setupTrm()
{
  Trm.beginTrm();
  Trm.printlnStrTrm("Device initialization");
  Trm.printlnStrTrm("---------------------");
  Trm.messagelnTrm("+ SSD1306 initialized", DELAY_MESSAGE);
}

void messagelnTrm(const char *str)
{
  Trm.messagelnTrm(str, DELAY_MESSAGE);
}

void screenInfoBc()
{
  Trm.clearTrm();
  Trm.printlnStrTrm("v5.1");
  Trm.printlnStrTrm("---------------------");
  Trm.printlnStrTrm("TaskScheduler use");
  Trm.printlnStrTrm("One screen");
  Trm.printlnStrTrm("Calibration MPU");
  Trm.printlnStrTrm("No saving to flash");
  Trm.printlnStrTrm("No sleep");
  // Пауза перед выводом результата калибровки
  // while (digitalRead(pinBc));
  delay_ms(DELAY_MESSAGE);
}

void outputDisplay()
{
  static int prevScreen = -1;

  if (digitalRead(pSetup) == 0)
  {
    selectScreen = scrSetup;
  }
  if (digitalRead(pBc) == 0)
  {
    selectScreen = calculBC;
  }

  // При смене экрана сбросить флаги ввода у нового меню, чтобы не срабатывало
  // авто-нажатие Use/Down/Up/Decr/Incr от кнопки, которая ещё удерживается
  // после перехода (см. баг №1 в README_BUGS).
  if (selectScreen != prevScreen)
  {
    switch (selectScreen)
    {
    case scrKey:
      Key.resetInput();
      break;
    case scrSetup:
      Setup.resetInput();
      break;
    case scrEnvirn:
      Envirn.resetInput();
      break;
    case scrScope:
      Scope.resetInput();
      break;
    case scrRifle:
      Rifle.resetInput();
      break;
    case scrBullet:
      Bullet.resetInput();
      break;
    case scrMotion:
      Motion.resetInput();
      break;
    case scrSetImu:
      SetImu.resetInput();
      break;
    default:
      break; // calculBC — Menu не используется
    }
    prevScreen = selectScreen;
  }

  switch (selectScreen)
  {
  case scrKey:
    screenKey();
    break;
  case scrSetup:
    screenSetup();
    break;
  case scrEnvirn:
    screenEnvirn();
    break;
  case scrScope:
    screenScope();
    break;
  case scrRifle:
    screenRifle();
    break;
  case scrBullet:
    screenBullet();
    break;
  case scrMotion:
    screenMotion();
    break;
  case calculBC:
    calculBc();
    selectScreen = scrKey;
    break;
  case scrSetImu:
    screenSetImu();
    break;
  default:
    screenKey();
    break;
  }
}

void screenKey()
{
  /*-------------------------------------------------------------------------------------------------*
    | Переменные для экрана Key:               |    с датчиков   |        вручную        |          |
    --------------------------------------------------------------------------------------------------
    |  0  | Крен винтовки............| шкала   |  int tiltGun    |           -           | шкала    | onOffIMU = ON, ограничение tiltCritic
    --------------------------------------------------------------------------------------------------
    |  1  | Вертикальная поправка....| float   |       -         | float correcVert_ml   | (MIL/MOA)| CkOFF: 2 знака
    |     |                          | int     |                 |                       | (клики)  | CkON: round до целого
    |  2  | Горизонтальная поправка..| float   |       -         | float correcHoriz_ml  | (MIL/MOA)| CkOFF: 2 знака
    |     |                          | int     |                 |                       | (клики)  | CkON: round до целого
    --------------------------------------------------------------------------------------------------
    | 3.1 | Дальность до цели........| m   720 |       -         | int range             | (m)      | по Use, demoRangeSize = RANGE
    | 3.2 | Размер цели в MIL........| MIL 2.50|       -         | float mlTarget        | (MIL)    | по Use, demoRangeSize = SIZE, scopMilMoa = 1
    |     | Размер цели в MOA........| MOA 8.59|       -         | float moaTarget       | (MOA)    | по Use, demoRangeSize = SIZE, scopMilMoa = 0
    --------------------------------------------------------------------------------------------------
    |4-5.1| Направление ветра........| стрелка |       -         | int dirWind           | (o'clok) | по Use, demoWindTarget = WIND, ветер с направления
    | 6.1 | Скорость ветра...........| ms 8    |       -         | float spWind          | (ms)     | по Use, demoWindTarget = WIND
    --------------------------------------------------------------------------------------------------
    |4-5.2| Направление цели.........| стрелка |       -         | float dirTarget       | (o'clok) | по Use, demoWindTarget = TARGET, цель на направление
    | 6.2 | Скорость цели............| ms 8    |       -         | float spTarget        | (ms)     | по Use, demoWindTarget = TARGET
    --------------------------------------------------------------------------------------------------
    |  7  | УМЦ......................| <˚ 15   | int targetAngle | int targetAngleManual | (˚)      | onOffIMU = ON / OFF
    *-------------------------------------------------------------------------------------------------*/

  Key.beginMenu();
  button controlKey = {
      .Use = 1,
      .Up = 1,
      .Down = 1,
      .Decr = 1,
      .Incr = 1};
  Key.controlButon(&controlKey);
  int lineUse = Key.updateLineUse(&controlKey); // возвращает номер линии на которой произошло нажатие 'USE' по умолчания lineUse==0
  int linesKey[] = {3, 4, 6, 7};

  static float scrCorrecVert, scrCorrecHoriz, mlTargetMin, moaTargetMin, moaTarget;

  // Mil/Moa
  switch (scopMilMoa)
  {
  case 0:
    Key.lineSens(moa15x7_bits, 0, 15, 7, 0);
    scrCorrecVert = correcVert_ml * MOA_PER_MIL;
    scrCorrecHoriz = correcHoriz_ml * MOA_PER_MIL;
    /*
    1. Пользователь в MIL-режиме выставил mlTarget = 5.0 (цель 100 см → 200 м).
       Дальность считается как sizeTarget × 10 / mlTarget = 200.
    2. Переключил прицел на MOA. Без синхронизации moaTarget остался бы старым
       (например, дефолтным 36.0), и range = sizeTarget × 10 × MOA_PER_MIL / moaTarget = 100 × 34.377 / 36 = 95.5 м — дальность изменилась.
    3. С синхронизацией moaTarget = 5.0 × 3.4377 = 17.185, и range = 100 × 34.377 / 17.185 = 200 м — дальность та же.
    Каждый кадр в MIL-режиме moaTarget подтягивается к актуальному mlTarget —
    при переключении в MOA дисплей сразу показывает корректное значение.
    */
    mlTarget = moaTarget / MOA_PER_MIL; // закометировать, если не нужна синхронизация дальностии в MIL при изменении дальности в MOA
    break;
  case 1:
    Key.lineSens(mil15x7_bits, 0, 15, 7, 0);
    scrCorrecVert = correcVert_ml;
    scrCorrecHoriz = correcHoriz_ml;
    moaTarget = mlTarget * MOA_PER_MIL;
    break;
  }
  // Батарея и отображение её заряда через 'batteryCharge'
  Key.lineSens(bat15x7_z0_bits, 49, 15, 7, 0);
  Key.fillRect(51, 2, batteryCharge, 3);

  Key.hFrame = 16;
  Key.yLineShift = 10; // сдвиг по оси Y
  // Линия 0
  switch (onOffIMU)
  {
  case OFF:                                    // IMU Off
    Key.activeLines(&controlKey, linesKey, 3); // активных линий меню из указанных в 'linesKey' четыре -> 3,4,6,7
    // Линия 7
    Key.lineBitmapFrame(umc_bits, 7), Key.lineBitmap(gr_bits, 18, 7);
    targetAngleManual = Key.lineChangeInt(&controlKey, targetAngleManual, 1, -60, 60, 7);
    break;
  case ON:                                     // IMU On
    Key.activeLines(&controlKey, linesKey, 2); // активных линий меню из указанных в 'linesKey' три -> 3,4,6
    Key.lineTiltBar(tiltGun, tiltCritic, 0);   // высота 8 пикселов
    Key.lineBitmapFrame(umc_bits, 7), Key.lineBitmap(gr_bits, 18, 7), Key.lineInt(targetAngle, 7);
    break;
  }
  // Линия 1,2
  // CkOFF: поправка в реальных MIL/MOA (float, 2 знака), склонна к "дрожанию"
  //   выравнивания при значении 0.00 — если в младшем разряде есть цифра, всё ок.
  // CkON: клики (int), round до целого — стабильное выравнивание по правому краю.
  Key.dottedFrame(2, 1);
  if (scopClickOnOff == ON)
  {
    // CkON — поправки в кликах прицела, клики целые: округляем до ближайшего
    Key.lineInt(int(round(scrCorrecVert / scopClick)), 1);
    Key.lineInt(int(round(scrCorrecHoriz / scopClick)), 2);
  }
  else
  {
    // CkOFF — поправки в реальных MIL/MOA (scopClick = 1.00, деление нейтрально)
    Key.lineFloat(scrCorrecVert / scopClick, 1);
    Key.lineFloat(scrCorrecHoriz / scopClick, 2);
  }

#if 0 // для использования с вкл/выкл в меню кликов
    switch (scopClickOnOff)
    {
    case OFF: //scopClick Off
      //Key.lineFloat(correcVert_ml, 1);
      //Key.lineBitmapTr(trUp7x7_bits, 1); // Треуголник указавыающий направление корректировки
      //Key.lineFloat(correcHoriz_ml, 2);
      //Key.lineBitmapTr(trL7x7_bits, 2); // Треуголник указавыающий направление корректировки
      Key.lineFloat(scrCorrecVert, 1);
      Key.lineFloat(scrCorrecHoriz, 2);
      break;
    case ON: //scopClick On
      //Key.lineFloat(correcVert_ml / scopClick, 1);
      //Key.lineFloat(correcHoriz_ml / scopClick, 2);
      Key.lineFloat(scrCorrecVert / scopClick, 1);
      Key.lineFloat(scrCorrecHoriz / scopClick, 2);
      break;
    }
#endif
  // Линия 3

  if (lineUse == 3) // по нажатию 'Use' перключения ввода данных для дальность/размер
  {
    demoRangeSize = !demoRangeSize;
  }
  switch (demoRangeSize)
  {
  case SIZE:
    Key.lineBitmapFrame(scop13x13_6_bits, 3);
    if (scopMilMoa == 1)
    {
      mlTargetMin = float(sizeTarget) / 100.0f; // минимальный размера цели в тыс. (для ограничения расчета дальности), max range 1000 м
      mlTarget = Key.lineChangeFloat(&controlKey, mlTarget, 0.01, mlTargetMin, 10.00f, 3);
      range = (sizeTarget * 10.0f) / mlTarget;
    }
    else
    {
      // MOA: range(m) = sizeTarget(cm) × 10 × MOA_PER_MIL / moaTarget
      // MOA_PER_MIL (3.4377) переводит MOA → mrad; 10 — тот же (см, mrad) → метры
      moaTargetMin = float(sizeTarget) * MOA_PER_MIL / 100.0f; // max range 1000 м
      moaTarget = Key.lineChangeFloat(&controlKey, moaTarget, 0.01, moaTargetMin, 10.0f * MOA_PER_MIL, 3);
      range = (sizeTarget * 10.0f * MOA_PER_MIL) / moaTarget;
    }
    break;
  case RANGE:
    Key.lineCharFrame("m", 3);
    Key.lineInt(int(round(range)), 3);
    break;
  }

  // Линия 4,5,6
  if (lineUse == 4) // по нажатию 'Use' перключения ввода данных для ветер/цель
  {
    demoWindTarget = !demoWindTarget;
  }
  switch (demoWindTarget)
  {
  case WIND:
    Key.dottedFrame(3, 4);
    dirWind = Key.lineClock(&controlKey, wind_bits, dirWind, WIND, 4); // ветер с направления
    Key.lineCharFrame("ms", 6), spWind = Key.lineChangeInt(&controlKey, spWind, 1, 0, 30, 6);
    break;
  case TARGET:
    Key.dottedFrame(3, 4);
    dirTarget = Key.lineClock(&controlKey, target_bits, dirTarget, TARGET, 4); // цель на направления
    Key.lineCharFrame("ms", 6), spTarget = Key.lineChangeInt(&controlKey, spTarget, 1, 0, 30, 6);
    break;
  }
  Key.runMenu();
  //_WRITE_TO_SERIAL("Линия  выбранная: ",line);
  //_WRITE_TO_SERIAL("Линия с нажатием: ",lineUse);
}

void screenSetup()
{
  /*------------------------------------------------------------------------*
    |  Переменные для экрана 'SETUP':                                         |
    ---------------------------------------------------------------------------
    | 1 | "SETUP".............................................................|
    | 2 | "Motion" ................................| selectScreen = scrMotion |
    | 3 | "Rifle" .................................| selectScreen = scrRifle  |
    | 4 | "Bullet" ................................| selectScreen = scrBullet |
    | 5 | "Scope" .................................| selectScreen = scrScope  |
    | 6 | "Envirn" ................................| selectScreen = scrEnvirn |
    *------------------------------------------------------------------------*/
  Setup.beginMenu();
  button controlSetup = {
      .Use = 1,
      .Up = 1,
      .Down = 1,
      .Decr = 1,
      .Incr = 1};
  Setup.controlButon(&controlSetup);
  int lineUse = Setup.updateLineUse(&controlSetup);
  int linesSetup[] = {2, 3, 4, 5, 6};
  Setup.yLineShift = 0; // отмена сдвига по оси Y
  // Линия 1
  Setup.lineTitle("SETUP", 1);
  Setup.yLineShift = 3; // зазор - сдвиг по оси Y
  switch (readsIMU)
  {
  case OFF: // MPU не читается
    Setup.activeLines(&controlSetup, linesSetup, 3);
    // Линия 2
    Setup.lineCharFrame("Envirn", 2);
    if (lineUse == 2)
    {
      selectScreen = scrEnvirn;
    } // перход в 'screenEnvirn'
    // Линия 3
    Setup.lineCharFrame("Scope", 3);
    if (lineUse == 3)
    {
      selectScreen = scrScope;
    } // перход в 'screenScope'
    // Линия 4
    Setup.lineCharFrame("Bullet", 4);
    if (lineUse == 4)
    {
      selectScreen = scrBullet;
    } // перход в 'screenBullet'
    // Линия 5
    Setup.lineCharFrame("Rifle", 5);
    if (lineUse == 5)
    {
      selectScreen = scrRifle;
    } // перход в 'screenRifle'
    break;
  case ON: // MPU читается
    Setup.activeLines(&controlSetup, linesSetup, 4);
    // Линия 2
    Setup.lineCharFrame("Motion", 2);
    if (lineUse == 2)
    {
      selectScreen = scrMotion;
    } // перход в 'screenMotion'
    // Линия 3
    Setup.lineCharFrame("Envirn", 3);
    if (lineUse == 3)
    {
      selectScreen = scrEnvirn;
    } // перход в 'screenEnvirn'
    // Линия 4
    Setup.lineCharFrame("Scope", 4);
    if (lineUse == 4)
    {
      selectScreen = scrScope;
    } // перход в 'screenScope'
    // Линия 5
    Setup.lineCharFrame("Bullet", 5);
    if (lineUse == 5)
    {
      selectScreen = scrBullet;
    } // перход в 'screenBullet'
    // Линия 6
    Setup.lineCharFrame("Rifle", 6);
    if (lineUse == 6)
    {
      selectScreen = scrRifle;
    } // перход в 'screenRifle'
    break;
  }
  // Линия 7
  // Setup.lineCharFrame(" -", 7);//резерв для возможного параметра, добвать 7 в linesSetup[] и +1 в activeLines
  Setup.runMenu();
  //_WRITE_TO_SERIAL("Линия  выбранная: ",line);
  //_WRITE_TO_SERIAL("Линия с нажатием: ",lineUse);
}

void screenMotion()
{
  /*--------------------------------------------------------------------------------------------*
    | Переменные для экрана 'Motion':                                                             |
    -----------------------------------------------------------------------------------------------
    | 1 | "Motion"................................................................................|
    | 2 | enable/disable........................................|         | int onOffIMU    |     |
    | 3 | "Tilt˚"...............................................|         | int tiltCritic  |     |
    | 4 | "Calibr"................................................................................|
    | 5 | Показания 'roll (Y,Z)', вокруг X (крена) завал .......| R˚ 0.00 |                 | (˚) |
    | 6 | Показания 'pitch (X,Z)', вокруг Y (тангажа) умц ......| P˚ 0.00 |                 | (˚) |
    | 4 | "SetIMU"................................................................................|
    *--------------------------------------------------------------------------------------------*/
  Motion.beginMenu();
  button controlMotion = {
      .Use = 1,
      .Up = 1,
      .Down = 1,
      .Decr = 1,
      .Incr = 1};
  Motion.controlButon(&controlMotion);
  static int lineWork;
  int lineUse = Motion.updateLineUse(&controlMotion);
  int linesMotion[] = {2, 3, 4, 7};
  Motion.yLineShift = 0; // отмена сдвига по оси Y
  // Линия 1
  Motion.lineTitle("Motion", 1);
  Motion.dottedFrame(2, 1);
  // Линия 2
  // onOffIMU = Motion.lineState(&controlMotion, onOffIMU, 2); //разкоментировать, если изменять состояние нажатием 'Incr' -> '1'/'Decr'-> '0',
  // тогда `if (lineUse == 2){onOffIMU = !onOffIMU;}` закоментировать
  if (lineUse == 2) // изменение нажатием Use
  {
    onOffIMU = !onOffIMU;
  }
  switch (onOffIMU)
  {
  case OFF: // IMU Off
    Motion.activeLines(&controlMotion, linesMotion, 0);
    Motion.lineCharFrame("disable", 2);
    break;
  case ON: // IMU On
    lineWork = Motion.activeLines(&controlMotion, linesMotion, 3);
    Motion.lineCharFrame("enable", 2);
    // Линия 2
    // Motion.yLineShift = 3;
    Motion.lineCharFrame("Tilt", 3);
    Motion.lineBitmap(gr_bits, 30, 3);
    tiltCritic = Motion.lineChangeInt(&controlMotion, tiltCritic, 1, 1, 5, 3); // Линия 3
    // Линия 4,5,6
    // Motion.yLineShift = 6;
    Motion.dottedFrame(3, 4);
    Motion.lineChar("Calibr", 4);
    if (lineWork == 4)
    {
      Motion.lineFrame(3, 4);
    }
    if (lineUse == 4)
    {
      callbackCalibrateImu();
      // controlMotion.Up = 0;
      // Motion.selectLine = 2; // Перейти на линию выше, чтоб при входе в Motion из Setup по Use не включалась калибровка
    }
    else
    {
      Motion.lineBitmap(roll_bits, 3, 5);
      Motion.lineBitmap(gr_bits, 18, 5);
      Motion.lineInt(tiltGun, 5); // вокруг X (крен) 'roll (Y,Z)', завал влево/вправо
      Motion.lineBitmap(umc_bits, 3, 6);
      Motion.lineBitmap(gr_bits, 18, 6);
      Motion.lineInt(targetAngle, 6); // вокруг Y (тангаж) 'pitch (X,Z)', умц вверх/вниз
    }

    Motion.lineCharFrame("SetIMU", 7);
    if (lineUse == 7)
    {
      selectScreen = scrSetImu;
    } // перход в 'scrSetImu'
    break;
  }

  Motion.runMenu();
  //_WRITE_TO_SERIAL("Линия  выбранная: ",line);
  //_WRITE_TO_SERIAL("Линия с нажатием: ",lineUse);
}

void screenSetImu()
{
  /*-----------------------------------------------------------------*
  |  Переменные для экрана 'SetIMU':                                 |
  --------------------------------------------------------------------
  | 2 | "Ax".................................| Ax 792 | int axManual |
  | 2 | "Ay".................................| Ay 587 | int ayManual |
  | 2 | "Az".................................| Az 867 | int azManual |
  | 2 | "Gx".................................| Gx  71 | int gxManual |
  | 2 | "Gy".................................| Gy -22 | int gyManual |
  | 2 | "Gz".................................| Gz -23 | int gzManual |
  *------------------------------------------------------------------*/

  /*==============================================*
  | Смещения MPU6050
  *===============================================*
  | AccelOffsetX: 792
  |      OffsetY: 587
  |      OffsetZ: 867
  |................................................
  |  GyroOffsetX: 71
  |      OffsetY: -22
  |      OffsetZ: -23
  *===============================================*
  | Средние значения MPU6050
  *===============================================*
  | acelX   acelY   acelZ   giroX   giroY   giroZ
  | 0       0       16387   -1      2       0
  *===============================================*/
  SetImu.beginMenu();
  static int16_t axManual = 792;
  static int16_t ayManual = 587;
  static int16_t azManual = 867;
  static int16_t gxManual = 71;
  static int16_t gyManual = -22;
  static int16_t gzManual = -23;
  button controlSetImu = {
      .Use = 1,
      .Up = 1,
      .Down = 1,
      .Decr = 1,
      .Incr = 1};
  SetImu.controlButon(&controlSetImu);
  // SetImu.updateLineUse(&controlSetImu);// Закоментировал, так как от Use не применяю
  int linesSetImu[] = {2, 3, 4, 5, 6, 7};
  SetImu.activeLines(&controlSetImu, linesSetImu, 5);
  SetImu.yLineShift = 0; // отмена сдвига по оси Y
  int lineUse = SetImu.updateLineUse(&controlSetImu);
  if (lineUse == 7)
  {
    selectScreen = scrMotion;
  }
  // Линия 1
  SetImu.lineTitle("SetIMU", 1);
  SetImu.yLineShift = 3;
  // Линия 2
  SetImu.lineCharFrame("Ax", 2);
  axManual = SetImu.lineChangeInt(&controlSetImu, axManual, 1, 780, 800, 2);
  mpu.setAccelOffsetX(axManual);
  // Линия 3
  SetImu.lineCharFrame("Ay", 3);
  ayManual = SetImu.lineChangeInt(&controlSetImu, ayManual, 1, 580, 590, 3);
  mpu.setAccelOffsetY(ayManual);
  // Линия 4
  SetImu.lineCharFrame("Az", 4);
  azManual = SetImu.lineChangeInt(&controlSetImu, azManual, 1, 860, 870, 4);
  mpu.setAccelOffsetZ(azManual);
  // Линия 5
  SetImu.lineCharFrame("Gx", 5);
  gxManual = SetImu.lineChangeInt(&controlSetImu, gxManual, 1, 70, 73, 5);
  mpu.setGyroOffsetX(gxManual);
  // Линия 6
  SetImu.lineCharFrame("Gy", 6);
  gyManual = SetImu.lineChangeInt(&controlSetImu, gyManual, 1, -20, -23, 6);
  mpu.setGyroOffsetY(gyManual);
  // Линия 7
  SetImu.lineCharFrame("Gz", 7);
  gzManual = SetImu.lineChangeInt(&controlSetImu, gzManual, 10, -20, -23, 7);
  mpu.setGyroOffsetZ(gzManual);
  SetImu.runMenu();

#ifdef _SERIAL_SCREEN_SET_IMU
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
#endif
}

void screenRifle()
{
  /*-------------------------------------------------------------------------*
    |  Переменные для экрана 'Rifle':                                          |
    ----------------------------------------------------------------------------
    | 1 | "Rifle"..............................................................|
    | 2 | Twist (шаг нарезов)..................| Tw 320 | int twist     | (mm) |
    | 3 | Muzzle velocity (дул. скорость пули).| M 820  | int muzzleV   | (ms) |
    | 4 | Zero range (нуль пристрелки).........| Z 300  | int rangeZero | (m)  |
    *--------------------------------------------------------------------------*/
  Rifle.beginMenu();
  button controlRifle = {
      .Use = 1,
      .Up = 1,
      .Down = 1,
      .Decr = 1,
      .Incr = 1};
  Rifle.controlButon(&controlRifle);
  int linesRifle[] = {2, 3, 4};
  Rifle.activeLines(&controlRifle, linesRifle, 2);
  Rifle.yLineShift = 0; // отмена сдвига по оси Y
  // Линия 1
  Rifle.lineTitle("Rifle", 1);
  Rifle.yLineShift = 3;
  // Линия 2
  Rifle.lineCharFrame("Tw", 2);
  twist = Rifle.lineChangeInt(&controlRifle, twist, 1, 150, 400, 2);
  // Линия 3
  Rifle.lineCharFrame("Mu", 3);
  muzzleV = Rifle.lineChangeInt(&controlRifle, muzzleV, 1, 600, 999, 3);
  // Линия 4
  Rifle.lineCharFrame("Zr", 4);
  rangeZero = Rifle.lineChangeInt(&controlRifle, rangeZero, 10, 50, 500, 4);
  Rifle.runMenu();
  //_WRITE_TO_SERIAL("Линия  выбранная: ",line);
  //_WRITE_TO_SERIAL("Линия с нажатием: ",lineUse);
}

void screenBullet()
{
  /*--------------------------------------------------------------------------*
    | Переменные для экрана 'Bullet':                                           |
    -----------------------------------------------------------------------------
    | 1 | Caliber (калибр)..................| C 7.82  | float caliber   | (mm)  |
    | 2 | BC1 (баллистический коэф 1).......| G 0.44  | float bc1       |  -    |
    | 3 | Weight (вес пули).................| W 9.59  | float bulWeight | (grm) | удалить, так как не учитывается в расчете
    | 4 | Length (длина пули)...............| L 33.54 | float bulLength | (mm)  | удалить, так как не учитывается в расчете
    *---------------------------------------------------------------------------*/
  Bullet.beginMenu();
  button controlBullet = {
      .Use = 1,
      .Up = 1,
      .Down = 1,
      .Decr = 1,
      .Incr = 1};
  Bullet.controlButon(&controlBullet);
  // Bullet.updateLineUse(&controlBullet);//// Закоментировал, так как от Use ничего не зависит
  int linesBullet[] = {2, 3, 4, 5};
  Bullet.activeLines(&controlBullet, linesBullet, 3);
  Bullet.yLineShift = 0; // отмена сдвига по оси Y
  // Линия 1
  Bullet.lineTitle("Bullet", 1);
  Bullet.yLineShift = 3;
  // Линия 2
  Bullet.lineCharFrame("C", 2);
  caliber = Bullet.lineChangeFloat(&controlBullet, caliber, 0.01, 5.00, 9.99, 2);
  // Линия 3
  Bullet.lineCharFrame("G", 3);
  bc1 = Bullet.lineChangeFloat(&controlBullet, bc1, 0.01, 0.20, 0.99, 3);
  // Линия 4
  Bullet.lineCharFrame("w", 4);
  bulWeight = Bullet.lineChangeFloat(&controlBullet, bulWeight, 0.01, 3.00, 15.00, 4);
  // Линия 5
  Bullet.lineCharFrame("L", 5);
  bulLength = Bullet.lineChangeFloat(&controlBullet, bulLength, 0.01, 10.00, 50.00, 5);

  Bullet.runMenu();
  //_WRITE_TO_SERIAL("Линия  выбранная: ",line);
  //_WRITE_TO_SERIAL("Линия с нажатием: ",lineUse);
}

void screenScope()
{
  /*-------------------------------------------------------------------------------------------------------------------*
    |  Переменные для экрана 'Scope':                                                                                  |
    --------------------------------------------------------------------------------------------------------------------
    | 1 | "Scope"......................................................................................................|
    | 2 | Размер цели ...............................| TS 180   | int sizeTarget      | (sm)                           |
    | 3 | Scope height (высота уст. прицела).........| Sh 70    | int scopH           | (mm)                           |
    | 4 | Reticle Type MA/MIL (тип сетки)............|Rtc MA/MIL| byte scopMilMoa     |                                |
    | 5 | Click adjustments ON/OFF (клики вкл/выкл)..|CkON/CkOFF| byte scopClickOnOff |                                |
    | 6 | Click adjustments value (цена деления).....| Ck 0.10  | float scopClick     | (в ед. scopMilMoa: MOA или MIL)|
    |   |   └─ отображается ТОЛЬКО при CkON;                                                                           |
    |   |      при CkOFF строка скрыта, scopClick = 1.00 (поправки в реальных MIL/MOA)                                 |
    *------------------------------------------------------------------------------------------------------------------*/
  Scope.beginMenu();
  static button controlScope = {
      .Use = 1,
      .Up = 1,
      .Down = 1,
      .Decr = 1,
      .Incr = 1};
  Scope.controlButon(&controlScope);
  int lineUse = Scope.updateLineUse(&controlScope); // закоментировать, если изменять состояние 'Incr' -> '1'/'Decr'-> '0' в Линии 4

  int linesScope[] = {2, 3, 4, 5, 6};
  // Линия 6 (Ck) существует только при CkON — при CkOFF скрыта
  int workLine = (scopClickOnOff == ON) ? 4 : 3;
  Scope.activeLines(&controlScope, linesScope, workLine);
  Scope.yLineShift = 0; // отмена сдвига по оси Y
  // Линия 1
  Scope.lineTitle("Scope", 1);
  Scope.yLineShift = 3;
  // Линия 2
  Scope.lineCharFrame("Ts", 2);
  sizeTarget = Scope.lineChangeInt(&controlScope, sizeTarget, 5, 10, 600, 2); // Target Size размер цели в см.
  // Линия 3
  Scope.lineCharFrame("Hgh", 3);
  scopH = Scope.lineChangeInt(&controlScope, scopH, 1, 10, 100, 3);
  // Линия 4: тип сетки Rtc MA / Rtc MIL
  if (lineUse == 4)
  {
    scopMilMoa = !scopMilMoa;
    // Сброс цены клика на стандарт под сетку — только при CkON.
    // При CkOFF scopClick = 1.00 (поправки в реальных MOA/MIL), Rtc на него не влияет.
    if (scopClickOnOff == ON)
    {
      scopClick = (scopMilMoa == 1) ? 0.10f : 0.25f; // дефолт под тип сетки при переклюячения с MIL на MOA
    }
  }
  switch (scopMilMoa)
  {
  case 0:
    Scope.lineCharFrame("Rtc MA", 4);
    break;
  case 1:
    Scope.lineCharFrame("Rtc MIL", 4);
    break;
  }
  // Линия 5: CkOFF / CkON
  if (lineUse == 5)
  {
    scopClickOnOff = !scopClickOnOff;
    if (scopClickOnOff == ON)
    {
      // Включили клики — дефолт под текущую сетку (MIL = 0.10, MOA = 0.25)
      scopClick = (scopMilMoa == 1) ? 0.10f : 0.25f;
    }
    else
    {
      // Выключили — нейтральный делитель, поправки в реальных MOA/MIL
      scopClick = 1.0f;
    }
  }
  switch (scopClickOnOff)
  {
  case OFF:
    Scope.lineCharFrame("CkOFF", 5);
    break;
  case ON:
    Scope.lineCharFrame("CkON", 5);
    break;
  }
  // Линия 6: значение Ck — только при CkON
  if (scopClickOnOff == ON)
  {
    Scope.lineCharFrame("Ck", 6);
    scopClick = Scope.lineChangeFloat(&controlScope, scopClick, 0.05, 0.05, 1.0, 6);
  }

  Scope.runMenu();
}

void screenEnvirn()
{
  /*-------------------------------------------------------------------------------------------------*
    | Переменные для экрана Senser:         |       c датчиков         |        вручную       |        |
    ----------------------------------------------------------------------------------------------------
    | 1 | "Envirn".....................................................................................|
    | 2 | Tемпература..............| С˚ 15  | float temperatureSensC   | int temperatureManC  | (С˚)   |
    | 3 | Давление.................| Pr 750 | float pressureSensMmHg   | int pressureManMmHg  | (mmHg) |
    | 4 | Высота...................| Al9999 | float altitudeSensMeters | int altitudeManMeter | (m)    |
    *-------------------------------------------------------------------------------------------------*/
  Envirn.beginMenu();
  button controlEnvirn = {
      .Use = 1,
      .Up = 1,
      .Down = 1,
      .Decr = 1,
      .Incr = 1};
  Envirn.controlButon(&controlEnvirn);
  int lineUse = Envirn.updateLineUse(&controlEnvirn); // закоментировать, если изменять состояние 'Incr' -> '1'/'Decr'-> '0' в Линии 4
  int linesEnvirn[] = {2, 3, 4, 5};
  Envirn.lineTitle("Envirn", 1);
  Envirn.dottedFrame(2, 1);
  if (readsPRS == ON)
  { //'== 1' BMP читается, '== 0' BMP не читается
    // onOffPRS = Envirn.lineState(&controlEnvirn, onOffPRS, 2);//разкоментировать, если изменять состояние 'Incr' -> '1'/'Decr'-> '0',
    // а `if (lineUse == 2){onOffPRS = !onOffPRS;}` закоментировать
    if (lineUse == 2) // изменение нажатием Use
    {
      onOffPRS = !onOffPRS;
    }
    switch (onOffPRS)
    {
    case OFF: // BMP Off и ' = 0' BMP не читается
      Envirn.activeLines(&controlEnvirn, linesEnvirn, 3);
      Envirn.lineCharFrame("disable", 2);
      Envirn.lineCharFrame("C", 3);
      Envirn.lineBitmap(gr_bits, 18, 3);
      temperatureManC = Envirn.lineChangeInt(&controlEnvirn, temperatureManC, 1, -40, 40, 3);
      Envirn.lineCharFrame("Pr", 4);
      pressureManMmHg = Envirn.lineChangeInt(&controlEnvirn, pressureManMmHg, 1, 700, 800, 4);
      Envirn.lineCharFrame("Al", 5);
      altitudeManMeter = Envirn.lineChangeInt(&controlEnvirn, altitudeManMeter, 1, 0, 3000, 5);
      break;
    case ON: // BMP On и ' = 1' BMP читается
      Envirn.activeLines(&controlEnvirn, linesEnvirn, 0);
      Envirn.lineCharFrame("enable", 2);
      Envirn.lineChar("C", 3);
      Envirn.lineBitmap(gr_bits, 18, 3);
      Envirn.lineInt(int(round(temperatureSensC)), 3);
      Envirn.lineChar("Pr", 4);
      Envirn.lineInt(int(round(pressureSensMmHg)), 4);
      Envirn.lineChar("Al", 5);
      Envirn.lineInt(int(round(altitudeSensMeters)), 5);
      break;
    }
  }
  else
  {
    Envirn.activeLines(&controlEnvirn, linesEnvirn, 2);
    Envirn.lineCharFrame("C", 2);
    Envirn.lineBitmap(gr_bits, 18, 2);
    temperatureManC = Envirn.lineChangeInt(&controlEnvirn, temperatureManC, 1, -40, 40, 2);
    Envirn.lineCharFrame("Pr", 3);
    pressureManMmHg = Envirn.lineChangeInt(&controlEnvirn, pressureManMmHg, 1, 700, 800, 3);
    Envirn.lineCharFrame("Al", 4);
    altitudeManMeter = Envirn.lineChangeInt(&controlEnvirn, altitudeManMeter, 1, 0, 3000, 4);
  }
  Envirn.runMenu();
}

#endif // _SCREENS_H

//******************************************************************************
//  END OF FILE
//******************************************************************************