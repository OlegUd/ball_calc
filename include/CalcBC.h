#ifndef _CALCBC_H
#define _CALCBC_H

#include "Config.h"
#include "Globals.h"
//#include "tiny_bclibc/engine.h"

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
  float range;   // (m)
  int rangeZero; // (m)
  int muzzleV;   // (m/s)
  float bc1;
  float caliber;   // (mm)
  float bulWeight; // (g)
  float bulLength; // (mm)
  int twist;       // (mm)
  int scopH;       // (mm)

  // Ветер / цель
  float spWind;    // (m/s)
  float dirWind;   // (o'clock)
  int spTarget;    // (m/s)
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

  in.range = range;
  in.rangeZero = rangeZero;
  in.muzzleV = muzzleV;
  in.bc1 = bc1;
  in.caliber = caliber;
  in.bulWeight = bulWeight;
  in.bulLength = bulLength;
  in.twist = twist;
  in.scopH = scopH;
  in.spWind = spWind;
  in.dirWind = dirWind;
  in.spTarget = spTarget;
  in.dirTarget = dirTarget;
}

// Формулы расчёта БК (legacy-наследие). Перенесены один-в-один из старого calculBc().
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
  float correcVert_sm = correcVert_inches * 2.54;                                                        // (cm)
  out.correcVert_ml = (correcVert_sm / in.range) * 10;                                                   // (ml)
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

#ifdef _USE_TINY_BCLIBC

#include "tiny_bclibc.h"

// ─── G1 / G7 таблицы (mach[], cd[]) ───
#define TINY_BCLIBC_G1_SIZE 159
static const float tiny_bclibc_g1_mach[159] = {
    0.05f,
    0.075f,
    0.1f,
    0.125f,
    0.15f,
    0.175f,
    0.2f,
    0.225f,
    0.25f,
    0.275f,
    0.3f,
    0.325f,
    0.35f,
    0.375f,
    0.4f,
    0.425f,
    0.45f,
    0.475f,
    0.5f,
    0.525f,
    0.55f,
    0.575f,
    0.6f,
    0.625f,
    0.65f,
    0.675f,
    0.7f,
    0.725f,
    0.75f,
    0.775f,
    0.8f,
    0.825f,
    0.85f,
    0.875f,
    0.9f,
    0.925f,
    0.95f,
    0.975f,
    1.0f,
    1.025f,
    1.05f,
    1.075f,
    1.1f,
    1.125f,
    1.15f,
    1.175f,
    1.2f,
    1.225f,
    1.25f,
    1.275f,
    1.3f,
    1.325f,
    1.35f,
    1.375f,
    1.4f,
    1.425f,
    1.45f,
    1.475f,
    1.5f,
    1.525f,
    1.55f,
    1.575f,
    1.6f,
    1.625f,
    1.65f,
    1.675f,
    1.7f,
    1.725f,
    1.75f,
    1.775f,
    1.8f,
    1.825f,
    1.85f,
    1.875f,
    1.9f,
    1.925f,
    1.95f,
    1.975f,
    2.0f,
    2.025f,
    2.05f,
    2.075f,
    2.1f,
    2.125f,
    2.15f,
    2.175f,
    2.2f,
    2.225f,
    2.25f,
    2.275f,
    2.3f,
    2.325f,
    2.35f,
    2.375f,
    2.4f,
    2.425f,
    2.45f,
    2.475f,
    2.5f,
    2.525f,
    2.55f,
    2.575f,
    2.6f,
    2.625f,
    2.65f,
    2.675f,
    2.7f,
    2.725f,
    2.75f,
    2.775f,
    2.8f,
    2.825f,
    2.85f,
    2.875f,
    2.9f,
    2.925f,
    2.95f,
    2.975f,
    3.0f,
    3.025f,
    3.05f,
    3.075f,
    3.1f,
    3.125f,
    3.15f,
    3.175f,
    3.2f,
    3.225f,
    3.25f,
    3.275f,
    3.3f,
    3.325f,
    3.35f,
    3.375f,
    3.4f,
    3.425f,
    3.45f,
    3.475f,
    3.5f,
    3.525f,
    3.55f,
    3.575f,
    3.6f,
    3.625f,
    3.65f,
    3.675f,
    3.7f,
    3.725f,
    3.75f,
    3.775f,
    3.8f,
    3.825f,
    3.85f,
    3.875f,
    3.9f,
    3.925f,
    3.95f,
    3.975f,
    4.0f,
};
static const float tiny_bclibc_g1_cd[159] = {
    0.249637f,
    0.248654f,
    0.243251f,
    0.239214f,
    0.235965f,
    0.233252f,
    0.230928f,
    0.224409f,
    0.221473f,
    0.21885f,
    0.216483f,
    0.214328f,
    0.212351f,
    0.210528f,
    0.208836f,
    0.20726f,
    0.205784f,
    0.204398f,
    0.200668f,
    0.199448f,
    0.198657f,
    0.197838f,
    0.198893f,
    0.19991f,
    0.202362f,
    0.205616f,
    0.210412f,
    0.216973f,
    0.225797f,
    0.236019f,
    0.249504f,
    0.265557f,
    0.284597f,
    0.308212f,
    0.336635f,
    0.367767f,
    0.401511f,
    0.435463f,
    0.46979f,
    0.502799f,
    0.531934f,
    0.556822f,
    0.577932f,
    0.594397f,
    0.608785f,
    0.620349f,
    0.628926f,
    0.636215f,
    0.641053f,
    0.645514f,
    0.647082f,
    0.648625f,
    0.650142f,
    0.649399f,
    0.648814f,
    0.64824f,
    0.646731f,
    0.645075f,
    0.64345f,
    0.641857f,
    0.640104f,
    0.637549f,
    0.635044f,
    0.632388f,
    0.629258f,
    0.62619f,
    0.623041f,
    0.619639f,
    0.616305f,
    0.613035f,
    0.609828f,
    0.60629f,
    0.602794f,
    0.599365f,
    0.596f,
    0.592698f,
    0.589457f,
    0.586274f,
    0.582581f,
    0.579333f,
    0.576143f,
    0.573009f,
    0.569929f,
    0.566902f,
    0.563926f,
    0.561f,
    0.558122f,
    0.555002f,
    0.552373f,
    0.549785f,
    0.547237f,
    0.544728f,
    0.542258f,
    0.539825f,
    0.537428f,
    0.535331f,
    0.533276f,
    0.531249f,
    0.529251f,
    0.52728f,
    0.525535f,
    0.523872f,
    0.522229f,
    0.520608f,
    0.519006f,
    0.517657f,
    0.516334f,
    0.515027f,
    0.513736f,
    0.512459f,
    0.511196f,
    0.510299f,
    0.509288f,
    0.508289f,
    0.507299f,
    0.506321f,
    0.505352f,
    0.504706f,
    0.503968f,
    0.503236f,
    0.502512f,
    0.501795f,
    0.501189f,
    0.500686f,
    0.500187f,
    0.499693f,
    0.499204f,
    0.498718f,
    0.498237f,
    0.49776f,
    0.497383f,
    0.497101f,
    0.496822f,
    0.496545f,
    0.49627f,
    0.495998f,
    0.495727f,
    0.495459f,
    0.495193f,
    0.494928f,
    0.494666f,
    0.494406f,
    0.494147f,
    0.493891f,
    0.493636f,
    0.493384f,
    0.493133f,
    0.492884f,
    0.492637f,
    0.492391f,
    0.492591f,
    0.49245f,
    0.492311f,
    0.492172f,
    0.492035f,
    0.491898f,
    0.491762f,
    0.491627f,
    0.491493f,
};

// #define TINY_BCLIBC_G7_SIZE 159
static const float tiny_bclibc_g7_mach[159] = {
    0.05f,
    0.075f,
    0.1f,
    0.125f,
    0.15f,
    0.175f,
    0.2f,
    0.225f,
    0.25f,
    0.275f,
    0.3f,
    0.325f,
    0.35f,
    0.375f,
    0.4f,
    0.425f,
    0.45f,
    0.475f,
    0.5f,
    0.525f,
    0.55f,
    0.575f,
    0.6f,
    0.625f,
    0.65f,
    0.675f,
    0.7f,
    0.725f,
    0.75f,
    0.775f,
    0.8f,
    0.825f,
    0.85f,
    0.875f,
    0.9f,
    0.925f,
    0.95f,
    0.975f,
    1.0f,
    1.025f,
    1.05f,
    1.075f,
    1.1f,
    1.125f,
    1.15f,
    1.175f,
    1.2f,
    1.225f,
    1.25f,
    1.275f,
    1.3f,
    1.325f,
    1.35f,
    1.375f,
    1.4f,
    1.425f,
    1.45f,
    1.475f,
    1.5f,
    1.525f,
    1.55f,
    1.575f,
    1.6f,
    1.625f,
    1.65f,
    1.675f,
    1.7f,
    1.725f,
    1.75f,
    1.775f,
    1.8f,
    1.825f,
    1.85f,
    1.875f,
    1.9f,
    1.925f,
    1.95f,
    1.975f,
    2.0f,
    2.025f,
    2.05f,
    2.075f,
    2.1f,
    2.125f,
    2.15f,
    2.175f,
    2.2f,
    2.225f,
    2.25f,
    2.275f,
    2.3f,
    2.325f,
    2.35f,
    2.375f,
    2.4f,
    2.425f,
    2.45f,
    2.475f,
    2.5f,
    2.525f,
    2.55f,
    2.575f,
    2.6f,
    2.625f,
    2.65f,
    2.675f,
    2.7f,
    2.725f,
    2.75f,
    2.775f,
    2.8f,
    2.825f,
    2.85f,
    2.875f,
    2.9f,
    2.925f,
    2.95f,
    2.975f,
    3.0f,
    3.025f,
    3.05f,
    3.075f,
    3.1f,
    3.125f,
    3.15f,
    3.175f,
    3.2f,
    3.225f,
    3.25f,
    3.275f,
    3.3f,
    3.325f,
    3.35f,
    3.375f,
    3.4f,
    3.425f,
    3.45f,
    3.475f,
    3.5f,
    3.525f,
    3.55f,
    3.575f,
    3.6f,
    3.625f,
    3.65f,
    3.675f,
    3.7f,
    3.725f,
    3.75f,
    3.775f,
    3.8f,
    3.825f,
    3.85f,
    3.875f,
    3.9f,
    3.925f,
    3.95f,
    3.975f,
    4.0f,
};
static const float tiny_bclibc_g7_cd[159] = {
    0.0915244f,
    0.0948114f,
    0.097215f,
    0.0991212f,
    0.100706f,
    0.102066f,
    0.103259f,
    0.104323f,
    0.105284f,
    0.106161f,
    0.106968f,
    0.107716f,
    0.108413f,
    0.109065f,
    0.10968f,
    0.11026f,
    0.11081f,
    0.111332f,
    0.110056f,
    0.110528f,
    0.11098f,
    0.111414f,
    0.111831f,
    0.112567f,
    0.113337f,
    0.114083f,
    0.114806f,
    0.115508f,
    0.116191f,
    0.116855f,
    0.117502f,
    0.118132f,
    0.118746f,
    0.124071f,
    0.138833f,
    0.154875f,
    0.172266f,
    0.191082f,
    0.325342f,
    0.344535f,
    0.364357f,
    0.384812f,
    0.405905f,
    0.427642f,
    0.378595f,
    0.375973f,
    0.373424f,
    0.370945f,
    0.368531f,
    0.366181f,
    0.36389f,
    0.35415f,
    0.351032f,
    0.347998f,
    0.345044f,
    0.342167f,
    0.339364f,
    0.33663f,
    0.333965f,
    0.331363f,
    0.328824f,
    0.326345f,
    0.323923f,
    0.321555f,
    0.319241f,
    0.316978f,
    0.314765f,
    0.312598f,
    0.310478f,
    0.308401f,
    0.306368f,
    0.304375f,
    0.302422f,
    0.300508f,
    0.298631f,
    0.29679f,
    0.294984f,
    0.293212f,
    0.291472f,
    0.289764f,
    0.288087f,
    0.28644f,
    0.284822f,
    0.283232f,
    0.281669f,
    0.280133f,
    0.278622f,
    0.277137f,
    0.275676f,
    0.274238f,
    0.272824f,
    0.271433f,
    0.270063f,
    0.268714f,
    0.267386f,
    0.266079f,
    0.264791f,
    0.263522f,
    0.262272f,
    0.261041f,
    0.259827f,
    0.25863f,
    0.257451f,
    0.256288f,
    0.255142f,
    0.254011f,
    0.255043f,
    0.253354f,
    0.251691f,
    0.250054f,
    0.248443f,
    0.246856f,
    0.245293f,
    0.243753f,
    0.242236f,
    0.240742f,
    0.239269f,
    0.237818f,
    0.236388f,
    0.234978f,
    0.233588f,
    0.232217f,
    0.230865f,
    0.229532f,
    0.228218f,
    0.226921f,
    0.225641f,
    0.224379f,
    0.223133f,
    0.221904f,
    0.220691f,
    0.219493f,
    0.218311f,
    0.217144f,
    0.215992f,
    0.214854f,
    0.21373f,
    0.212621f,
    0.211525f,
    0.210442f,
    0.209373f,
    0.208316f,
    0.207272f,
    0.206241f,
    0.205221f,
    0.204214f,
    0.203218f,
    0.202234f,
    0.201261f,
    0.195309f,
    0.196916f,
    0.198525f,
    0.200137f,
    0.201751f,
    0.203368f,
    0.204987f,
    0.206609f,
    0.208234f,
    0.20986f,
};

void calcBcTiny(const BcInput &in, BcOutput &out)
{
  memset(&out, 0, sizeof(out));

  TINY_BCLIBC_Shot shot = {0};
  shot.bc = (real_t)in.bc1;
  shot.muzzle_velocity_fps = (real_t)in.muzzleV / 0.3048f;
  shot.weight_grain = (real_t)in.bulWeight * 15.4323583529f;
  shot.diameter_inch = (real_t)in.caliber / 25.4f;
  shot.length_inch = (real_t)in.bulLength / 25.4f;
  shot.twist_inch = (real_t)in.twist / 25.4f;
  shot.sight_height_ft = (real_t)in.scopH / 304.8f;
  shot.altitude_ft = (real_t)in.altitude_feet;
  shot.temp_c = ((real_t)in.temperature_F - 32.0f) * 5.0f / 9.0f;
  shot.pressure_hpa = (real_t)in.pressure_Millibars;
  shot.humidity = 0.0f;
  shot.latitude_deg = (real_t)NAN; // Coriolis off (как в legacy)
  shot.azimuth_deg = (real_t)NAN;
  shot.cant_angle_rad = 0.0f;
  shot.look_angle_rad = 0.0f; // zero-поиск для плоского выстрела
  shot.barrel_elevation_rad = 0.0f;
  shot.barrel_azimuth_rad = 0.0f;
  shot.config = TINY_BCLIBC_Config_default();

  // Таблица (G1 по умолчанию — совпадение с legacy bc1=0.49)
  shot.mach_data = tiny_bclibc_g1_mach;
  shot.cd_data = tiny_bclibc_g1_cd;
  shot.drag_table_size = TINY_BCLIBC_G1_SIZE;

  // Ветер
  TINY_BCLIBC_Wind wind;
  if (in.spWind > 0.0f)
  {
    wind.velocity_fps = (real_t)in.spWind / 0.3048f;
    wind.direction_from_rad = (real_t)in.dirWind / 12.0f * 2.0f * (real_t)M_PI;
    wind.until_distance_ft = TINY_BCLIBC_MAX_WIND_DIST_FT;
    wind.max_distance_ft = TINY_BCLIBC_MAX_WIND_DIST_FT;
    shot.winds = &wind;
    shot.wind_count = 1;
  }

  // Build physics
  TINY_BCLIBC_CurvePoint curve[TINY_BCLIBC_G1_SIZE - 1];
  TINY_BCLIBC_ShotProps props;
  if (tiny_bclibc_build_shot_props(&shot, curve, &props) != TINY_BCLIBC_OK)
  {
    _WRITE_TO_SERIAL("tiny_bclibc build_shot_props: ", tiny_bclibc_last_error());
    return;
  }

  // Zero angle (плоский look = 0)
  real_t range_zero_ft = (real_t)in.rangeZero / 0.3048f;
  real_t zero_angle_rad = 0.0f;
  if (tiny_bclibc_find_zero_angle(&props, range_zero_ft, &zero_angle_rad) != TINY_BCLIBC_OK)
  {
    _WRITE_TO_SERIAL("tiny_bclibc find_zero_angle: ", tiny_bclibc_last_error());
    return;
  }

  // Установить look + barrel elevation, пересобрать
  shot.look_angle_rad = (real_t)in.tar_pitch * (real_t)M_PI / 180.0f;
  shot.barrel_elevation_rad = shot.look_angle_rad + zero_angle_rad;
  if (tiny_bclibc_build_shot_props(&shot, curve, &props) != TINY_BCLIBC_OK)
  {
    _WRITE_TO_SERIAL("tiny_bclibc build_shot_props(2): ", tiny_bclibc_last_error());
    return;
  }

  // Точка на дальности
  real_t range_ft = (real_t)in.range / 0.3048f;
  TINY_BCLIBC_BaseTrajData raw;
  TINY_BCLIBC_TrajectoryData point;
  if (tiny_bclibc_integrate_at(&props, TINY_BCLIBC_KEY_POS_X, range_ft, &raw, &point) != TINY_BCLIBC_OK)
  {
    _WRITE_TO_SERIAL("tiny_bclibc integrate_at: ", tiny_bclibc_last_error());
    return;
  }

  // ─── Результаты ───
  out.correcVert_ml = -point.drop_angle_rad * 1000.0f;
  out.correcHoriz_Wind_ml = point.windage_angle_rad * 1000.0f;
  out.correcHoriz_Drift_ml = 0.0f; // spin drift уже в windage_angle_rad

  float sin_tgt = sinf((float)in.dirTarget / 12.0f * 2.0f * (float)M_PI);
  out.correcHoriz_Target_ml = (float)in.spTarget * point.time * sin_tgt * 1000.0f / (float)in.range;

  out.correcHoriz_ml = out.correcHoriz_Wind_ml + out.correcHoriz_Target_ml + out.correcHoriz_Drift_ml;

  // Поля для _SERIAL_BC (не все точные аналоги legacy — см. примечание)
  out.ts = point.time;
  out.muzzleDistance_fps = point.velocity_fps;
  out.pathInches = point.slant_height_ft * 12.0f;
  out.dropInches = -point.drop_angle_rad * range_ft * 12.0f; // приближённо
  out.muzzleV_fps = (real_t)in.muzzleV / 0.3048f;
  out.range_Yards = (real_t)in.range / 0.9144f;
  out.rangeZero_Yards = (real_t)in.rangeZero / 0.9144f;
  out.scopH_inches = (real_t)in.scopH / 25.4f;
  out.twist_inches = (real_t)in.twist / 25.4f;
  out.caliber_inches = (real_t)in.caliber / 25.4f;
  out.bulWeight_gn = (real_t)in.bulWeight * 15.4323583529f;
  out.bulLength_inches = (real_t)in.bulLength / 25.4f;
  out.spWind_mph = (real_t)in.spWind / 0.44704f;
  out.retardationCoeffRate = 0.5f; // N/A в tiny — оставлено для _SERIAL_BC
  out.sg = props.stability_coefficient;
}

#endif // _USE_TINY_BCLIBC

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
#ifdef _USE_TINY_BCLIBC
  calcBcTiny(in, out);
#else
  calcBcLegacy(in, out);
#endif
  applyBcOutput(out);
  printBcOutput(in, out);
}

#endif // _CALCBC_H

//******************************************************************************
//  END OF FILE
//******************************************************************************