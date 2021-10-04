/*
  BMP085 / BMP180 Barometric Pressure & Temperature Sensor. Output for BMP085_processing.pde
  Read more: http://www.jarzebski.pl/arduino/czujniki-i-sensory/czujniki-cisnienia-bmp085-bmp180.html
  GIT: https://github.com/jarzebski/Arduino-BMP085-BMP180
  Web: http://www.jarzebski.pl
  (c) 2014 by Korneliusz Jarzebski
 */

#include <Wire.h>
#include <BMP085.h>

BMP085 bmp;

void setup() 
{
  SerialUSB.begin(115200);

  // Initialize BMP085 or BMP180 sensor
  // Ultra high resolution: BMP085_ULTRA_HIGH_RES
  // (default) High resolution: BMP085_HIGH_RES
  // Standard: BMP085_STANDARD
  // Ultra low power: BMP085_ULTRA_LOW_POWER
  while(!bmp.begin(BMP085_ULTRA_HIGH_RES))
  {
    delay(500);
  }
}

void loop()
{
  bmp.setSoftwareOversampling(0);// Отключите сверхдискретизацию программного обеспечения
  
  // Read true temperature & Pressure (Integer equations)
  // Считайте истинную температуру & Давление (Целочисленные уравнения)
  double realTemperature = bmp.readTemperature();
  long realPressure = bmp.readPressure();
  double realAltitude = bmp.getAltitude(realPressure);

  // Read true temperature & Pressure (Floating-point equations)
  // Считайте истинную температуру & Давление (Уравнения С плавающей точкой)
  double floatTemperature = bmp.readFloatTemperature();
  double floatPressure = bmp.readFloatPressure();
  double floatAltitude = bmp.getAltitude(floatPressure);

  // Read true temperature & Pressure (Floating-point equations)
  // Считайте истинную температуру & Давление (Уравнения С плавающей точкой)
  bmp.setSoftwareOversampling(1);// Включена сверхдискретизация программного обеспечения
  double sossTemperature = bmp.readFloatTemperature();
  double sossPressure = bmp.readFloatPressure();
  double sossAltitude = bmp.getAltitude(sossPressure);
  
  // Output
  SerialUSB.print(realTemperature);//целочисленная (integer), температура (С)
  SerialUSB.print(":");
  SerialUSB.print(floatTemperature);//с плавающей точкой (float), температура (С)
  SerialUSB.print(":");
  SerialUSB.print(sossTemperature);//сверхдискретизация (float+soss), температура (С)
  SerialUSB.print(":");
  SerialUSB.print(realPressure);//целочисленное (integer), давление (Pa)
  SerialUSB.print(":");
  SerialUSB.print(floatPressure);//с плавающей точкой (float), давление (Pa)
  SerialUSB.print(":");
  SerialUSB.print(sossPressure);//сверхдискретизация (float+soss), давление (Pa)
  SerialUSB.print(":");
  SerialUSB.print(realAltitude); //целочисленное (integer), высота (m)
  SerialUSB.print(":");
  SerialUSB.print(floatAltitude); //с плавающей точкой (float), высота (m)
  SerialUSB.print(":");
  SerialUSB.print(sossAltitude); //сверхдискретизация (float+soss), высота (m)
  SerialUSB.println();

}

