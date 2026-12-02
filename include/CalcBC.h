#ifndef _CALCBC_H
#define _CALCBC_H

#include "Incl.h"

//******************************************************************************
//  Секция определения констант
//******************************************************************************
#if _MODULE
#define _SERIAL_BC // Значения BC для вывода в сериал
#endif
#define M_PI 3.14159265358979323846

//******************************************************************************
//  Секция определения макросов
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

//<-- значения полученные расчетом БК
extern float correcVert_ml;
extern float correcHoriz_ml;
//<-- флаг активности
extern byte onOffPRS, onOffIMU;
//<-- значения используемые для расчета БК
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
extern int sizeTarget;  // Scope цель размер 180
extern float scopClick; // Scope цена клика опт. прицела
extern float caliber;   // Bullet калибр
extern float bc1;       // Bullet БК1 0.44
extern float bulWeight; // Bullet вес пули 11.34
extern float bulLength; // Bullet длина пули 32.54
//<-- значения атмосферы вручную
extern int temperatureManC;  // вручную температура (С˚)
extern int pressureManMmHg;  // вручную давление (mmHg)
extern int altitudeManMeter; // вручную высота (m)
//<-- значения атмосферы от сенсеров
extern float temperatureSensC;      // сенсер температура (С˚)
extern float temperatureSensF;      // сенсер температура (F˚)
extern float pressureSensMmHg;      // сенсер давление (mmHg)
extern float pressureSensMillibars; // сенсер давление (millibars)
extern float altitudeSensMeters;    // сенсер ввысота (m)
extern float altitudeSensFeet;      // сенсер ввысота (feet)
//<-- значение углов
extern int targetAngle;       //(˚), сенсер, умц вверх/вниз
extern int targetAngleManual; //(˚), вручную, умц

//******************************************************************************
//  Прототипы глобальных функций и объекты
//******************************************************************************

void calculBc(void);

//******************************************************************************
// Локальные переменные
//******************************************************************************

static float pressure_Millibars_P0 = 1013.25; // Pressure P0  (mbar) - константа
static float temperature_F;
static float pressure_Millibars;
static float altitude_feet;
static float tar_pitch;

//******************************************************************************
//  Описания функций (сначала глобальных, потом локальных)
//******************************************************************************

void calculBc()
{
  switch (onOffPRS)
  {
  case 0:                                            // PR ВЫКЛЮЧЕНЫ (данные вводятся вручную - manual)
    temperature_F = temperatureManC * 9 / 5 + 32;    // Tемпература (F) <- перевод (С) в (F) - temperatureManC
    pressure_Millibars = pressureManMmHg * 1.333224; // Pressure (mbar) <- перевод (мм.рт.ст.) в (mbar) - pressureManMmHg
    altitude_feet = altitudeManMeter / 0.3048;       // Высота (feet) <- перевод высоты из (м) в (футы) - altitudeManMeter
    break;
  case 1:                                       // PR ВКЛЮЧЕНЫ
    temperature_F = temperatureSensF;           // Tемпература (F)
    pressure_Millibars = pressureSensMillibars; // Pressure (mbar)
    altitude_feet = altitudeSensFeet;           // Высота расчитанная исходя из значения давления
    break;
  }
  switch (onOffIMU)
  {
  case 0: // IMU ВЫКЛЮЧЕНЫ (данные вводятся вручную - manual)
    tar_pitch = float(targetAngleManual);
    break;
  case 1: // IMU ВКЛЮЧЕНЫ
    tar_pitch = float(targetAngle);
    break;
  }
  // дульная скоростm  (m/s => fps)
  float muzzleV_fps = muzzleV / 0.3048;
  // Retardation coefficient
  float retardationCoeff = bc1 * 246 * pow(muzzleV_fps, 0.45);
  // Adjusted Retardation coefficient
  float adjRetardationCoeff = retardationCoeff * (460 + temperature_F) / (519 - altitude_feet / 280) * exp(altitude_feet / 31654) * (2 - pressure_Millibars / pressure_Millibars_P0);
  // Adjusted BC <- warning: unused variable 'adjBc' <- неиспользуемая переменная
  // float adjBc = bc1*(460+temperature_F)/(519-altitude_feet/280)*exp(altitude_feet/31654)*(2-pressure_Millibars/pressure_Millibars_P0);
  // Retardation coefficient rate
  float retardationCoeffRate = 0.5;
  // Дальность (m => yards)
  float range_Yards = range / 0.9144;
  // Speed (fps) на дистанции
  // float speedDistance = muzzleV_fps*pow((1-(3*retardationCoeffRate*range_Yards)/adjRetardationCoeff),(1/retardationCoeffRate));
  // Нуль пристрелки (нards)
  float rangeZero_Yards = rangeZero / 0.9144;
  // Drop (inches)
  float dropInches = pow((41.68 / muzzleV_fps) / ((1 / (range_Yards)) - (1 / (adjRetardationCoeff - (0.75 + 0.00006 * range_Yards) * retardationCoeffRate * range_Yards))), 2);
  // Drop at Zero - проверить вместо 0.5 должен быть 'retardationCoeffRate'???
  float dropAtZero = pow((41.68 / muzzleV_fps) / ((1 / (rangeZero_Yards)) - (1 / (adjRetardationCoeff - (0.75 + 0.00006 * rangeZero_Yards) * retardationCoeffRate * rangeZero_Yards))), 2);
  // Высота прицела (inches)
  float scopH_inches = scopH / 25.4;
  // Path (inches)
  float pathInches = -(dropInches + scopH_inches) + (dropAtZero + scopH_inches) * range_Yards / rangeZero_Yards;
  // Твист (inches)
  float twist_inches = twist / 25.4;
  // Калибр (inches)
  float caliber_inches = caliber / 25.4;
  // Вес пули в гранах (gn)
  float bulWeight_gn = bulWeight * 15.4323583529;
  // Длина пули (inches)
  float bulLength_inches = bulLength / 25.4;
  // Speed (fps) - скорость на дистанции
  float muzzleDistance_fps = muzzleV_fps * pow((1 - (3 * retardationCoeffRate * range_Yards) / adjRetardationCoeff), (1 / retardationCoeffRate));
  // SG- гироскопическая стабильность на дистанции
  float sg = ((bulWeight_gn * pow((20.62 * (pow(caliber_inches, 2.25))), 2)) / pow((twist_inches * pow(bulLength_inches, 2.25)), 2)) / (1 - (muzzleDistance_fps / 5705));
  // Подлётное время (s)
  float ts = (adjRetardationCoeff / muzzleV_fps) / (1 - retardationCoeffRate) * (pow((muzzleV_fps / muzzleDistance_fps), (1 - retardationCoeffRate)) - 1);
  // Energy (dj) - энергия пули на дистанции <- warning: unused variable 'dj' <- неиспользуемая переменная
  // float dj = (bulWeight_gn*pow(muzzleDistance_fps, 2)/450380)*1.3558179483314;
  /** ВП */
  // Для cos значение tar_pitch переводим в радианы => (tar_pitch*M_PI/180)символ 'M_PI' определяет значение pi=3.14159265358979323846
  float correcVert_inches = -pathInches - (dropInches * (1 - cos((tar_pitch * M_PI / 180)))); // (inches)
  float correcVert_sm = correcVert_inches * 2.54;                                             // (сm)
  correcVert_ml = (correcVert_sm / range) * 10;                                               // (ml)
  /** ГП */
  float spWind_mph = spWind / 0.44704; // Скорость ветра (m/s => mph)
  // ГП 'Wind'- разбил на множители:
  float correcHoriz_Wind_1 = (79.2 * range_Yards * spWind_mph / muzzleV_fps / (adjRetardationCoeff / range_Yards - 1 - retardationCoeffRate)) / range_Yards / (M_PI / 3.0f);
  float correcHoriz_Wind_2 = 100 * sin(dirWind / 12 * 2 * M_PI);
  float correcHoriz_Wind_ml = (correcHoriz_Wind_1 * correcHoriz_Wind_2) / 3.4377;
  // ГП 'Target'
  float correcHoriz_Target_sm = (spTarget * ts * sin(dirTarget / 12 * 2 * M_PI) * 100); // в расчете используется spTarget (m/s)
  float correcHoriz_Target_ml = (correcHoriz_Target_sm / range) * 10;
  // ГП 'Drift' - деривация
  float correcHoriz_Drift_sm = -(1.25 * (sg + 1.2) * pow(ts, 1.83)) * 2.54; // !!! не совпадает с 'numbers' в разряде сотых, почему ???
  float correcHoriz_Drift_ml = (correcHoriz_Drift_sm / range) * 10;
  // ГП суммарная
  correcHoriz_ml = correcHoriz_Wind_ml + correcHoriz_Target_ml + correcHoriz_Drift_ml;

#ifdef _SERIAL_BC // вывод расчета в SerialUSB
  _WRITE_TO_SERIAL("*============================================>", );
  _WRITE_TO_SERIAL("| Calcul_BC -->", );
  _WRITE_TO_SERIAL("| sensorIMU (ON-1,OFF-0): ", onOffIMU);
  _WRITE_TO_SERIAL("|  sensorPR (ON-1,OFF-0): ", onOffPRS);
  _WRITE_TO_SERIAL("*============================================>", );
  _WRITE_TO_SERIAL("|               range (m): ", range);
  _WRITE_TO_SERIAL("|           range (Yards): ", range_Yards);
  _WRITE_TO_SERIAL("|       rangeZero (Yards): ", rangeZero_Yards);
  _WRITE_TO_SERIAL("|            target Angle: ", tar_pitch);
  _WRITE_TO_SERIAL("|............................................", );
  _WRITE_TO_SERIAL("|           muzzleV (m/s): ", muzzleV);
  _WRITE_TO_SERIAL("|           muzzleV (fps): ", muzzleV_fps);
  _WRITE_TO_SERIAL("|    muzzleDistance (fps): ", muzzleDistance_fps);
  _WRITE_TO_SERIAL("|............................................", );
  _WRITE_TO_SERIAL("|          twist (inches): ", twist_inches);
  _WRITE_TO_SERIAL("|        caliber (inches): ", caliber_inches);
  _WRITE_TO_SERIAL("|          bulWeight (gn): ", bulWeight_gn);
  _WRITE_TO_SERIAL("|      bulLength (inches): ", bulLength_inches);
  _WRITE_TO_SERIAL("|                     bc1: ", bc1);
  _WRITE_TO_SERIAL("|          scopH (inches): ", scopH_inches);
  _WRITE_TO_SERIAL("|............................................", );
  _WRITE_TO_SERIAL("|         temperature (F): ", temperature_F);
  _WRITE_TO_SERIAL("|    pressure (Millibars): ", pressure_Millibars);
  _WRITE_TO_SERIAL("| pressure P0 (Millibars): ", pressure_Millibars_P0);
  _WRITE_TO_SERIAL("|         altitude (feet): ", altitude_feet);
  _WRITE_TO_SERIAL("|............................................", );
  _WRITE_TO_SERIAL("|           drop (inches): ", dropInches);
  _WRITE_TO_SERIAL("|     dropAtZero (inches): ", dropAtZero);
  _WRITE_TO_SERIAL("|           path (inches): ", pathInches);
  _WRITE_TO_SERIAL("|............................................", );
  _WRITE_TO_SERIAL("|        retardationCoeff: ", retardationCoeff);
  _WRITE_TO_SERIAL("|    retardationCoeffRate: ", retardationCoeffRate);
  _WRITE_TO_SERIAL("|     adjRetardationCoeff: ", adjRetardationCoeff);
  _WRITE_TO_SERIAL("|............................................", );
  _WRITE_TO_SERIAL("|                      sg: ", sg);
  _WRITE_TO_SERIAL("|                      ts: ", ts);
  _WRITE_TO_SERIAL("*-------------------------------------------->", );
  _WRITE_TO_SERIAL("|           correcVert_ml: ", correcVert_ml);
  _WRITE_TO_SERIAL("|      correcHoriz_Wind_1: ", correcHoriz_Wind_1);
  _WRITE_TO_SERIAL("|      correcHoriz_Wind_2: ", correcHoriz_Wind_2);
  _WRITE_TO_SERIAL("*-------------------------------------------->", );
  _WRITE_TO_SERIAL("|          correcHoriz_ml: ", correcHoriz_ml);
  _WRITE_TO_SERIAL("|............................................", );
  _WRITE_TO_SERIAL("|   correcHoriz Wind (ml): ", correcHoriz_Wind_ml);
  _WRITE_TO_SERIAL("|            spWind (mph): ", spWind_mph);
  _WRITE_TO_SERIAL("|            spWind (m/s): ", spWind);
  _WRITE_TO_SERIAL("|          dirWind (o'cl): ", dirWind);
  _WRITE_TO_SERIAL("|......................", );
  _WRITE_TO_SERIAL("| correcHoriz Target (ml): ", correcHoriz_Target_ml);
  _WRITE_TO_SERIAL("|          spTarget (m/s): ", spTarget);
  _WRITE_TO_SERIAL("|        dirTarget (o'cl): ", dirTarget);
  _WRITE_TO_SERIAL("|......................", );
  _WRITE_TO_SERIAL("|  correcHoriz Drift (ml): ", correcHoriz_Drift_ml);
  _WRITE_TO_SERIAL("*============================================>", );
#endif //_SERIAL_BC
}

#endif

//******************************************************************************
//  END OF FILE
//******************************************************************************