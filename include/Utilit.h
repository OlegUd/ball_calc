#ifndef _UTILIT_H
#define _UTILIT_H

//******************************************************************************
//  Заголовочные файлы используемых модулей
//******************************************************************************

#include <Arduino.h>
#include <Wire.h>
#include "Incl.h"

//******************************************************************************
//  Прототипы глобальных функций и объекты
//******************************************************************************

void delay_ms(unsigned long myDelay);
bool i2cBusRecovery();
void waitSerial();

//******************************************************************************
//  Описания глобальных функций
//******************************************************************************

/* Пауза в милисек., без остановки цикла */
void delay_ms(unsigned long myDelay)
{
  unsigned long delay = millis() + myDelay; // количество миллисекунд с момента старта + установленная задержка
  while (millis() < delay)
  {
  } // цикл крутится пока не выберет задержку
}

/**
 * [i2cBusRecovery - восстановление зависшей шины I2C.
 *  Если SDA удерживается в низком уровне (bus stuck), «толкаем» SCL
 *  до 9 раз, пока SDA не освободится, затем шлём STOP и переинициализируем Wire.
 *  Возвращает true, если шина восстановлена.]
 */
bool i2cBusRecovery()
{
  // Пины I2C на Arduino M0: SDA = 20 (PA22), SCL = 21 (PA23)
  const uint8_t SDA_PIN = 20;
  const uint8_t SCL_PIN = 21;

  // Переключаем в GPIO
  pinMode(SDA_PIN, INPUT_PULLUP);
  pinMode(SCL_PIN, OUTPUT);
  digitalWrite(SCL_PIN, HIGH);
  delayMicroseconds(10);

  // Если SDA уже высокий — шина в порядке, выходим
  if (digitalRead(SDA_PIN) == HIGH)
  {
    Wire.begin();
    return true;
  }

  // Толкаем SCL до 9 раз
  for (int i = 0; i < 9; i++)
  {
    digitalWrite(SCL_PIN, LOW);
    delayMicroseconds(5);
    digitalWrite(SCL_PIN, HIGH);
    delayMicroseconds(5);
    if (digitalRead(SDA_PIN) == HIGH)
      break; // SDA отпущен
  }

  // STOP: SDA LOW -> SCL HIGH -> SDA HIGH
  pinMode(SDA_PIN, OUTPUT);
  digitalWrite(SDA_PIN, LOW);
  delayMicroseconds(5);
  digitalWrite(SCL_PIN, HIGH);
  delayMicroseconds(5);
  digitalWrite(SDA_PIN, HIGH);
  delayMicroseconds(5);

  // Возвращаем I2C
  pinMode(SDA_PIN, INPUT_PULLUP);
  Wire.begin();

  return (digitalRead(SDA_PIN) == HIGH);
}

/* Ожидание чтения из SerialUSB символа, для продолжения */
void waitSerial()
{
  while (SerialUSB.available() && SerialUSB.read())
    ; // пустой буфер
  while (!SerialUSB.available())
  {
    SerialUSB.println(F("Отправьте любой символ, чтобы запустить эскиз."));
    delay_ms(500);
  }
  while (SerialUSB.available() && SerialUSB.read())
    ; // пустой буфер снова
}

#endif

//******************************************************************************
//  END OF FILE
//******************************************************************************