/**
 * Применение 'Комплементарного фильтра' (КФ)
 * 
 * Алгоритм:
 * "setup"
 * 1. Инициализируем MPU6050.
 * 2. Калибруем гиро.
 * 3. Читаем первичные нормализованные значения с акселя и расчитываем угла,
 *    которые будут начальными значениями для комплементарного фильтра.
 * 4. Фиксируем время опроса аксел и гиро.
 * 
 * "loop"
 * 1. Запрашиваем и получаем нормализованные значения с гиро и акселя.
 * 2. Расчитываем 'dt' - значение времени между опросами (разница между текущим
 *    значением времени и временем предыдущего опроса гироскопа).
 * 3. Расчитываем углы с акселя, на основе норм.значений и переводим в градусы:
 *      Y [(тангажа) 'pitch (X,Z)'] <- умц вверх/вниз
 *      X [(крена)   'roll  (Y,Z)'] <- завал влево/вправо
 * 4. Расчитываем углы с учетом КФ (w = 0.02 оптимально <- чем ближе к 1 тем меньше воздействие фильтра):
 *    complRoll  = (1-w) * (complRoll  + gyrNorm.XAxis * dt) + w * accRoll;   //угол roll (крена)
 *    complPitch = (1-w) * (complPitch + gyrNorm.YAxis * dt) + w * accPitch;  //угол pitch (тангажа)
 *                 |____| <- убирает НЧ составляющую          |__| <- убирает ВЧ составляющую сигнала
 */
#include <Wire.h>
#include <MPU6050.h>

MPU6050 mpu;

double timer;//период опроса 
double complPitch = 0;// (˚) вокруг Y (тангажа) 'pitch (X,Z)', умц вверх/вниз
double complRoll = 0;// (˚) вокруг X (крена) 'roll (Y,Z)', завал влево/вправо


void setup() {
  SerialUSB.begin(115200);

  mpu.begin(MPU6050_SCALE_2000DPS, MPU6050_RANGE_2G);
  mpu.calibrateGyro();
  //========= начальные устанвоки для углов =========//
  Vector accNorm = mpu.readNormalizeAccel();
  double accRoll  = atan(accNorm.YAxis / sqrt(accNorm.XAxis * accNorm.XAxis + accNorm.ZAxis * accNorm.ZAxis)) * RAD_TO_DEG;
  double accPitch = atan(-accNorm.XAxis / sqrt(accNorm.YAxis * accNorm.YAxis + accNorm.ZAxis * accNorm.ZAxis)) * RAD_TO_DEG;
  complRoll = accRoll;
  complPitch = accPitch;
  timer = micros();
}

void loop(){
  Vector accNorm = mpu.readNormalizeAccel();
  Vector gyrNorm = mpu.readNormalizeGyro();

  double dt = (double)(micros() - timer) / 1000000; // Calculate delta time
  timer = micros();

  // Расчет Pitch & Roll от акселя (˚)
  // если atan то выходные значения от  -π/2 to π/2 (radians), которые перводим в градусы (* RAD_TO_DEG)
  double accRoll  = atan(accNorm.YAxis / sqrt(accNorm.XAxis * accNorm.XAxis + accNorm.ZAxis * accNorm.ZAxis)) * RAD_TO_DEG;
  double accPitch = atan(-accNorm.XAxis / sqrt(accNorm.YAxis * accNorm.YAxis + accNorm.ZAxis * accNorm.ZAxis)) * RAD_TO_DEG;
  
  // Расчет Pitch & Rol в Комплементарном фильтре
  complRoll = 0.96 * (complRoll + gyrNorm.XAxis * dt) + 0.04 * accRoll;//(˚) вокруг X (крена) 'roll (Y,Z)', завал влево/вправо
  complPitch = 0.96 * (complPitch + gyrNorm.YAxis * dt) + 0.04 * accPitch;

  //передаем значения в 'Complementary_processing.pde'
  SerialUSB.print(accPitch);
  SerialUSB.print(":");
  SerialUSB.print(accRoll);
  SerialUSB.print(":");
  SerialUSB.print(complPitch);
  SerialUSB.print(":");
  SerialUSB.print(complRoll);
  SerialUSB.print(":");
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
}