#ifndef _CALCBC_H
#define _CALCBC_H

#include "Config.h"
#include "Globals.h"

//******************************************************************************
//  Секция определения констант
//******************************************************************************

static const float pressure_Millibars_P0 = 1013.25; // Pressure P0  (mbar) - константа

//******************************************************************************
//  Структуры: вход / выход расчёта БК
//******************************************************************************

struct BcInput
{
  // Флаги источников данных (для отладки / printBcOutput)
  byte onOffPRS;
  byte onOffIMU;

  // Атмосфера (выбрана по onOffPRS в fillBcInput)
  float temperature_F;
  float pressure_Millibars;
  float altitude_feet;

  // Угол цели (выбран по onOffIMU в fillBcInput)
  float tar_pitch;

  // Параметры выстрела
  float range;      // (m)
  int   rangeZero;  // (m)
  int   muzzleV;    // (m/s)
  float bc1;
  float caliber;    // (mm)
  float bulWeight;  // (g)
  float bulLength;  // (mm)
  int   twist;      // (mm)
  int   scopH;      // (mm)

  // Ветер / цель
  float spWind;    // (m/s)
  float dirWind;   // (o'clock)
  int   spTarget;  // (m/s)
  float dirTarget; // (o'clock)
};

struct BcOutput
{
  // Промежуточные (для отладки / printBcOutput)
  float range_Yards;
  float rangeZero_Yards;
  float muzzleV_fps;
  float muzzleDistance_fps;
  float twist_inches;
  float caliber_inches;
  float bulWeight_gn;
  float bulLength_inches;
  float scopH_inches;
  float retardationCoeff;
  float retardationCoeffRate;
  float adjRetardationCoeff;
  float spWind_mph;

  // Результаты
  float dropInches;
  float dropAtZero;
  float pathInches;
  float sg;
  float ts;
  float correcVert_ml;
  float correcHoriz_ml;
  float correcHoriz_Wind_1;
  float correcHoriz_Wind_2;
  float correcHoriz_Wind_ml;
  float correcHoriz_Target_ml;
  float correcHoriz_Drift_ml;
};

//******************************************************************************
//  Прототипы функций
//******************************************************************************

void fillBcInput(BcInput &in);
void calcBcLegacy(const BcInput &in, BcOutput &out);
void applyBcOutput(const BcOutput &out);
void printBcOutput(const BcInput &in, const BcOutput &out);
void calculBc(void);

//******************************************************************************
//  Описания функций
//******************************************************************************

// Чтение глобальных переменных → BcInput.
// Выбор источника (сенсор / вручную) для атмосферы и угла цели — здесь же.
void fillBcInput(BcInput &in)
{
  in.onOffPRS = onOffPRS;
  in.onOffIMU = onOffIMU;

  switch (onOffPRS)
  {
  case 0: // PR ВЫКЛЮЧЕНЫ (данные вводятся вручную - manual)
    in.temperature_F = temperatureManC * 9 / 5 + 32;
    in.pressure_Millibars = pressureManMmHg * 1.333224;
    in.altitude_feet = altitudeManMeter / 0.3048;
    break;
  case 1: // PR ВКЛЮЧЕНЫ
    in.temperature_F = temperatureSensF;
    in.pressure_Millibars = pressureSensMillibars;
    in.altitude_feet = altitudeSensFeet;
    break;
  }

  switch (onOffIMU)
  {
  case 0: // IMU ВЫКЛЮЧЕНЫ (данные вводятся вручную - manual)
    in.tar_pitch = float(targetAngleManual);
    break;
  case 1: // IMU ВКЛЮЧЕНЫ
    in.tar_pitch = float(targetAngle);
    break;
  }

  in.range     = range;
  in.rangeZero = rangeZero;
  in.muzzleV   = muzzleV;
  in.bc1       = bc1;
  in.caliber   = caliber;
  in.bulWeight = bulWeight;
  in.bulLength = bulLength;
  in.twist     = twist;
  in.scopH     = scopH;
  in.spWind    = spWind;
  in.dirWind   = dirWind;
  in.spTarget  = spTarget;
  in.dirTarget = dirTarget;
}

// Формулы расчёта БК (legacy). Перенесены один-в-один из старого calculBc().
void calcBcLegacy(const BcInput &in, BcOutput &out)
{
  // дульная скорость (m/s => fps)
  out.muzzleV_fps = in.muzzleV / 0.3048;
  // Retardation coefficient
  out.retardationCoeff = in.bc1 * 246 * pow(out.muzzleV_fps, 0.45);
  // Adjusted Retardation coefficient
  out.adjRetardationCoeff = out.retardationCoeff * (460 + in.temperature_F) / (519 - in.altitude_feet / 280) * exp(in.altitude_feet / 31654) * (2 - in.pressure_Millibars / pressure_Millibars_P0);
  // Retardation coefficient rate
  out.retardationCoeffRate = 0.5;
  // Дальность (m => yards)
  out.range_Yards = in.range / 0.9144;
  // Нуль пристрелки (yards)
  out.rangeZero_Yards = in.rangeZero / 0.9144;
  // Drop (inches)
  out.dropInches = pow((41.68 / out.muzzleV_fps) / ((1 / (out.range_Yards)) - (1 / (out.adjRetardationCoeff - (0.75 + 0.00006 * out.range_Yards) * out.retardationCoeffRate * out.range_Yards))), 2);
  // Drop at Zero (inches)
  out.dropAtZero = pow((41.68 / out.muzzleV_fps) / ((1 / (out.rangeZero_Yards)) - (1 / (out.adjRetardationCoeff - (0.75 + 0.00006 * out.rangeZero_Yards) * out.retardationCoeffRate * out.rangeZero_Yards))), 2);
  // Высота прицела (inches)
  out.scopH_inches = in.scopH / 25.4;
  // Path (inches)
  out.pathInches = -(out.dropInches + out.scopH_inches) + (out.dropAtZero + out.scopH_inches) * out.range_Yards / out.rangeZero_Yards;
  // Твист (inches)
  out.twist_inches = in.twist / 25.4;
  // Калибр (inches)
  out.caliber_inches = in.caliber / 25.4;
  // Вес пули в гранах (gn)
  out.bulWeight_gn = in.bulWeight * 15.4323583529;
  // Длина пули (inches)
  out.bulLength_inches = in.bulLength / 25.4;
  // Speed (fps) - скорость на дистанции
  out.muzzleDistance_fps = out.muzzleV_fps * pow((1 - (3 * out.retardationCoeffRate * out.range_Yards) / out.adjRetardationCoeff), (1 / out.retardationCoeffRate));
  // SG - гироскопическая стабильность на дистанции
  out.sg = ((out.bulWeight_gn * pow((20.62 * (pow(out.caliber_inches, 2.25))), 2)) / pow((out.twist_inches * pow(out.bulLength_inches, 2.25)), 2)) / (1 - (out.muzzleDistance_fps / 5705));
  // Подлётное время (s)
  out.ts = (out.adjRetardationCoeff / out.muzzleV_fps) / (1 - out.retardationCoeffRate) * (pow((out.muzzleV_fps / out.muzzleDistance_fps), (1 - out.retardationCoeffRate)) - 1);
  /** ВП */
  // Для cos значение tar_pitch переводим в радианы => (tar_pitch*M_PI/180)
  float correcVert_inches = -out.pathInches - (out.dropInches * (1 - cos((in.tar_pitch * M_PI / 180)))); // (inches)
  float correcVert_sm = correcVert_inches * 2.54; // (cm)
  out.correcVert_ml = (correcVert_sm / in.range) * 10; // (ml)
  /** ГП */
  out.spWind_mph = in.spWind / 0.44704; // Скорость ветра (m/s => mph)
  // ГП 'Wind' - разбил на множители:
  out.correcHoriz_Wind_1 = (79.2 * out.range_Yards * out.spWind_mph / out.muzzleV_fps / (out.adjRetardationCoeff / out.range_Yards - 1 - out.retardationCoeffRate)) / out.range_Yards / (M_PI / 3.0f);
  out.correcHoriz_Wind_2 = 100 * sin(in.dirWind / 12 * 2 * M_PI);
  out.correcHoriz_Wind_ml = (out.correcHoriz_Wind_1 * out.correcHoriz_Wind_2) / 3.4377;
  // ГП 'Target'
  float correcHoriz_Target_sm = (in.spTarget * out.ts * sin(in.dirTarget / 12 * 2 * M_PI) * 100); // в расчете используется spTarget (m/s)
  out.correcHoriz_Target_ml = (correcHoriz_Target_sm / in.range) * 10;
  // ГП 'Drift' - деривация
  float correcHoriz_Drift_sm = -(1.25 * (out.sg + 1.2) * pow(out.ts, 1.83)) * 2.54;
  out.correcHoriz_Drift_ml = (correcHoriz_Drift_sm / in.range) * 10;
  // ГП суммарная
  out.correcHoriz_ml = out.correcHoriz_Wind_ml + out.correcHoriz_Target_ml + out.correcHoriz_Drift_ml;
}

// Запись результатов расчёта в глобальные переменные (для экранов).
void applyBcOutput(const BcOutput &out)
{
  correcVert_ml = out.correcVert_ml;
  correcHoriz_ml = out.correcHoriz_ml;
}

// Отладочный вывод в SerialUSB (блок _SERIAL_BC).
void printBcOutput(const BcInput &in, const BcOutput &out)
{
#ifdef _SERIAL_BC
  _WRITE_TO_SERIAL("*============================================>", );
  _WRITE_TO_SERIAL("| Calcul_BC -->", );
  _WRITE_TO_SERIAL("|  sensorIMU (ON-1,OFF-0): ", in.onOffIMU);
  _WRITE_TO_SERIAL("|   sensorPR (ON-1,OFF-0): ", in.onOffPRS);
  _WRITE_TO_SERIAL("*============================================>", );
  _WRITE_TO_SERIAL("|               range (m): ", in.range);
  _WRITE_TO_SERIAL("|           range (Yards): ", out.range_Yards);
  _WRITE_TO_SERIAL("|       rangeZero (Yards): ", out.rangeZero_Yards);
  _WRITE_TO_SERIAL("|            target Angle: ", in.tar_pitch);
  _WRITE_TO_SERIAL("|............................................", );
  _WRITE_TO_SERIAL("|           muzzleV (m/s): ", in.muzzleV);
  _WRITE_TO_SERIAL("|           muzzleV (fps): ", out.muzzleV_fps);
  _WRITE_TO_SERIAL("|    muzzleDistance (fps): ", out.muzzleDistance_fps);
  _WRITE_TO_SERIAL("|............................................", );
  _WRITE_TO_SERIAL("|          twist (inches): ", out.twist_inches);
  _WRITE_TO_SERIAL("|        caliber (inches): ", out.caliber_inches);
  _WRITE_TO_SERIAL("|          bulWeight (gn): ", out.bulWeight_gn);
  _WRITE_TO_SERIAL("|      bulLength (inches): ", out.bulLength_inches);
  _WRITE_TO_SERIAL("|                     bc1: ", in.bc1);
  _WRITE_TO_SERIAL("|          scopH (inches): ", out.scopH_inches);
  _WRITE_TO_SERIAL("|............................................", );
  _WRITE_TO_SERIAL("|         temperature (F): ", in.temperature_F);
  _WRITE_TO_SERIAL("|    pressure (Millibars): ", in.pressure_Millibars);
  _WRITE_TO_SERIAL("| pressure P0 (Millibars): ", pressure_Millibars_P0);
  _WRITE_TO_SERIAL("|         altitude (feet): ", in.altitude_feet);
  _WRITE_TO_SERIAL("|............................................", );
  _WRITE_TO_SERIAL("|           drop (inches): ", out.dropInches);
  _WRITE_TO_SERIAL("|     dropAtZero (inches): ", out.dropAtZero);
  _WRITE_TO_SERIAL("|           path (inches): ", out.pathInches);
  _WRITE_TO_SERIAL("|............................................", );
  _WRITE_TO_SERIAL("|        retardationCoeff: ", out.retardationCoeff);
  _WRITE_TO_SERIAL("|    retardationCoeffRate: ", out.retardationCoeffRate);
  _WRITE_TO_SERIAL("|     adjRetardationCoeff: ", out.adjRetardationCoeff);
  _WRITE_TO_SERIAL("|............................................", );
  _WRITE_TO_SERIAL("|                      sg: ", out.sg);
  _WRITE_TO_SERIAL("|                      ts: ", out.ts);
  _WRITE_TO_SERIAL("*-------------------------------------------->", );
  _WRITE_TO_SERIAL("|           correcVert_ml: ", out.correcVert_ml);
  _WRITE_TO_SERIAL("|      correcHoriz_Wind_1: ", out.correcHoriz_Wind_1);
  _WRITE_TO_SERIAL("|      correcHoriz_Wind_2: ", out.correcHoriz_Wind_2);
  _WRITE_TO_SERIAL("*-------------------------------------------->", );
  _WRITE_TO_SERIAL("|          correcHoriz_ml: ", out.correcHoriz_ml);
  _WRITE_TO_SERIAL("|............................................", );
  _WRITE_TO_SERIAL("|   correcHoriz Wind (ml): ", out.correcHoriz_Wind_ml);
  _WRITE_TO_SERIAL("|            spWind (mph): ", out.spWind_mph);
  _WRITE_TO_SERIAL("|            spWind (m/s): ", in.spWind);
  _WRITE_TO_SERIAL("|          dirWind (o'cl): ", in.dirWind);
  _WRITE_TO_SERIAL("|......................", );
  _WRITE_TO_SERIAL("| correcHoriz Target (ml): ", out.correcHoriz_Target_ml);
  _WRITE_TO_SERIAL("|          spTarget (m/s): ", in.spTarget);
  _WRITE_TO_SERIAL("|        dirTarget (o'cl): ", in.dirTarget);
  _WRITE_TO_SERIAL("|......................", );
  _WRITE_TO_SERIAL("|  correcHoriz Drift (ml): ", out.correcHoriz_Drift_ml);
  _WRITE_TO_SERIAL("*============================================>", );
#endif //_SERIAL_BC
}

// Оркестратор: вход → расчёт → запись в глобалы → отладка.
// Контракт с внешним миром (Screens.h / main.cpp) не изменён.
void calculBc(void)
{
  BcInput in;
  BcOutput out;
  fillBcInput(in);
  calcBcLegacy(in, out);
  applyBcOutput(out);
  printBcOutput(in, out);
}

#endif // _CALCBC_H

//******************************************************************************
//  END OF FILE
//******************************************************************************