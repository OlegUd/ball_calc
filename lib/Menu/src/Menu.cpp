/*
 *
 * Изменения:
 * [1] Добавил '_' перед именем аргументов функций, что бы была возможность различать имена переменных внутри функций.
 * [2] Убрал 'positive'.
 * [3] Убрал работу OLED в метод класса.
 * [4] Можно обойтись без функции '.lineInt', на её месте прикрасно работает '.lineChangeInt' с неизменяющими значениями
 *     A = example.lineChangeInt(A, 0, 100, 100, 2);
 * [5] Изменил название 'lineBitmap' на 'lineBitmapFrame', так как при вборе этой линии выделяет её рамкой.
 *
 * Вывод для float: целой части => 'display.print(spTarget,0)',
 * для вывода после запятой ('n'- кол. разрядов)  => display.print(spTarget,n)
 *
 */

// #include <Arduino.h>  //file for the Arduino SDK
#include "Menu.h"
#include <SPI.h> //SPI Master library for Arduino Zero.
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <icns.h>           //иконки 'bitmap'
#include <Helvetica9pt7b.h> //h => ('A-Z' 13 тчк, '0-9' 12 тчк, 'a-z' 10-13 тчк)
                            //до след. символа по оси х ('0-9' 10 тчк, '.' 5 тчк, '-' 6 тчк)

// #include <Wire.h>     //TWI/I2C library for Arduino Zero
// #include <math.h>     //lib 'математика'

#define _WRITE_TO_SERIAL(text, val) \
  {                                 \
    SerialUSB.print(text);          \
    SerialUSB.println(val);         \
  } // макрос вывода данных в 'Serial' порт

#define M_PI 3.14159265358979323846
// инициализация дисплея
#define OLED_MOSI 9
#define OLED_CLK 10
#define OLED_DC 11
#define OLED_CS 12
#define OLED_RESET 13
Adafruit_SSD1306 display(OLED_MOSI, OLED_CLK, OLED_DC, OLED_RESET, OLED_CS);

Menu::Menu() {}

//******************************************************************************
//  Секция Терминал
//******************************************************************************

bool Menu::beginTrm()
{
  display.begin(SSD1306_SWITCHCAPVCC);
  display.setTextColor(WHITE);
  display.clearDisplay(); // очистить буфер дисплея
  display.setCursor(0, 0);
  display.display();
  return true;
}

bool Menu::beginCalibrtnTrm()
{
  display.clearDisplay(); // очистить буфер дисплея
  display.setRotation(0);
  display.setTextColor(WHITE);
  display.setTextSize(1);
  display.setFont();
  display.setCursor(0, 0);
  display.display();
  return true;
}

void Menu::clearTrm()
{
  display.clearDisplay();
  display.setCursor(0, 0);
  display.display();
}

void Menu::printlnStrTrm(const char *str)
{
  display.println(str);
  display.display();
}

void Menu::printStrTrm(const char *str)
{
  display.print(str);
  display.display();
}

void Menu::printlnIntTrm(int value)
{
  display.println(value);
  display.display();
}

void Menu::printIntTrm(int value)
{
  display.print(value);
  display.display();
}

void Menu::fillRectTrm(int x, int w)
{
  display.fillRect(x, display.getCursorY(), w, 8, 0);
  display.display();
}
void Menu::fillRect(int x, int y, int w, int h)
{
  display.fillRect(x, y, w, h, 1);
}

void Menu::lineBarsTrm(int x, int w, int c)
{
  display.fillRect(x, display.getCursorY() + 3, w, 1, c);
  display.display();
}

void Menu::progressBar(int zeroCounter)
{
  static int counter;
  static byte inv;

  if (zeroCounter == 0)
  {
    counter = 0;
    inv = 0;
  }
  // Вывод прогресса калибровки, при достижении конца строки (counterReady == 127) прогресс уменьшается
  if (counter == 42)
  { // если переполнение
    counter = 0;
    inv = !inv; // Флаг для переключения инверсии прогресса (inversion of progress)
  }
  switch (inv)
  {
  case 0:
    lineBarsTrm(0, (counter * 3), 1);
    break;
  case 1:
    lineBarsTrm((126 - (counter * 3)), 126, 0);
    break;
  }
  // SerialUSB.print("counterBar: ");SerialUSB.println(counter);
  counter++;
}

void Menu::setXCursorTrm(byte x)
{
  display.setCursor(x, display.getCursorY());
  display.display();
}

void Menu::messageTrm(const char *str, unsigned long pause)
{
  fillRectTrm(0, 127); // затираем
  setXCursorTrm(0);    // в начало строки
  printStrTrm(str);    // вывод строки
  delay_ms(pause);
  // fillRectTrm(0, 127); // затирание лишнее
}

void Menu::messagelnTrm(const char *str, unsigned long pause)
{
  printlnStrTrm(str); // вывод строки
  delay_ms(pause);
}

void Menu::messageStrIntTrm(const char *str, int value)
{
  printStrTrm(str);
  printIntTrm(value);
}

void Menu::messagelnStrIntTrm(const char *str, int value)
{
  printStrTrm(str);
  printlnIntTrm(value);
}

//******************************************************************************
//  Секция Меню
//******************************************************************************

bool Menu::beginMenu()
{
  display.clearDisplay();
  display.setRotation(1);
  display.setTextColor(WHITE);
  display.setFont(&Helvetica9pt7b); // Высота заглавных букв 13 тчк, цифр 12 тчк (надо всё высотой 12 тчк)
  return true;
}

void Menu::runMenu()
{
  display.display();
}

byte Menu::readPin(int pin)
{
  if (digitalRead(pin) == 0)
  {
    return 0;
  }
  else
  {
    return 1;
  }
}

void Menu::controlButon(struct button *p_button)
{
  p_button->Use = readPin(pUse);
  p_button->Up = readPin(pUp);
  p_button->Down = readPin(pDown);
  p_button->Decr = readPin(pLeft);
  p_button->Incr = readPin(pRight);
}

int Menu::updateLineUse(struct button *p_button)
{
  int myLineUse; // линия меню, на которой произошло нажатие 'ВВОД'
  if (p_button->Use == 0 && flagUse == 0)
  {              // если событие произошло и оно разрешенно,
    use = 1;     // <-- было: use = !use; (toggle «съедал» нажатие)
    flagUse = 1; // и запрещаем дальнейшее изменение
  }
  if (p_button->Use == 1 && flagUse == 1)
  {
    flagUse = 0; // если событие не произошло и оно запрещенно, то разрешаем для приема следующего события
  }
  if (use == 1 && selectLine)
  { // доп переменная 'use' работает как защита от антидребезга))
    myLineUse = selectLine;
    use = 0;
  }
  else
  {
    myLineUse = 0;
  }
  return myLineUse;
}

void Menu::resetInput()
{
  // Все флаги "уже нажато, ждём отпускания"
  flagUse = 1;
  flagIncrValue = 1;
  flagDecrValue = 1;
  flagIncrValueLong = 1;
  flagDecrValueLong = 1;
  flagIncrMove = 1;
  flagDecrMove = 1;
  flagIncrClockH = 1;
  flagDecrClockH = 1;
  flagTriger = 1;
  // Сбросить ожидающее срабатывание Use (на случай, если оно «зависло»)
  use = 0;
}

bool Menu::lineState(struct button *p_button, int valueState, byte myLine)
{
  if (myLine == selectLine)
  {
    // --- Кнопка [+] ---
    // Если есть событие [+] и оно разрешенно,
    if (p_button->Incr == 0)
    {
      if (flagIncrValue == 0) // новое нажатие — включаем
      {
        valueState = 1;    // то включаем
        flagIncrValue = 1; // и запрещаем дальнейшее изменение [+]
      }
      // иначе кнопка удерживается — ждём отпускания
    }
    else
    {
      flagIncrValue = 0; // отпущена — разрешаем следующее нажатие
    }
    // --- Кнопка [-] ---
    // Если есть событие [-] и оно разрешенно,
    if (p_button->Decr == 0)
    {
      if (flagDecrValue == 0)
      {
        valueState = 0;    // то выключаем
        flagDecrValue = 1; // и запрещаем дальнейшее изменение [-]
      }
    }
    else
    {
      flagDecrValue = 0; // иначе разрешаем дальнейшее изменение [-]
    }
  }
  return valueState;
}

int Menu::activeLines(struct button *p_button, int *menuLine, byte workLine)
{
  if (p_button->Up == 0 && flagDecrMove == 0)
  { // если ВВЕРХ и флаг поднят => разрешенно
    if (selectLine > menuLine[0])
    {                                    // и если выбранная линия старше (ниже) первой заданной линии, то
      numberLine--;                      // уменьшаем номер линии
      selectLine = menuLine[numberLine]; // и передвигаемся вверх
      flagDecrMove = 1;                  // флаг опускаем, было нажатие
    }
    else
    {
      selectLine = menuLine[0]; // иначе, чтоб не выйти вверх за пределы линий меню
    }
  }
  if (p_button->Up == 1 && flagDecrMove == 1)
  {                   // если было ВВЕРХ и флаг опущен
    flagDecrMove = 0; // то флаг поднимаем
  }

  if (p_button->Down == 0 && flagIncrMove == 0)
  { // если ВНИЗ и флаг поднят => разрешенно
    if (selectLine < menuLine[workLine])
    {                                    // и если выбранная линия младше (выше) рабочей линии, то
      numberLine++;                      // увеличиваем номер линии
      selectLine = menuLine[numberLine]; // и передвигаемся вниз
      flagIncrMove = 1;                  // флаг опускаем, было нажатие
    }
    else
    {
      selectLine = menuLine[workLine]; // иначе, чтоб не выйти вниз за пределы линий меню
    }
  }
  if (p_button->Down == 1 && flagIncrMove == 1)
  {                   // если было ВНИЗ и флаг опущен
    flagIncrMove = 0; // то флаг поднимаем
  }
  /**
   * Если были настройки меню:
   * В некоторых случаях требуется при одинаковом отображении линий меню иметь
   * разные из них рабочие (изменяемые) линии меню, например:
   * 'linesKey[4] = {3,4,6,7};' и 'key.activeLines(linesKey,3);' <- те изменяемыми/рабочими
   *  были заданны все линии и в том числе и последняя (7), то при изменении на:
   * 'key.activeLines(linesKey,2);' и если не включить нижеописанную строку кода, при нахождении
   * на последней линии (7) она всё равно останется выделенной, что бы это не происходило,
   * выпоняем нижеописанное условие: если 'номер линии' > установленной 'рабочей', то 'номер линии' = 0
   **/
  if (numberLine > workLine)
  {
    numberLine = 0;
  }
  /**
   * 'selectLine' текущая линия меню в рамках заданных рабочих 'workLine', если закометировать,
   * то не будет первоночального выделения начальной линии в меню&
   **/
  selectLine = menuLine[numberLine];
  return selectLine;
}

byte Menu::lineY(byte myLine)
{                     // у-координата 'Line', значение 'myLine' (1-7)
  byte yFrameGap = 1; // зазор по 'y' между фреймами = 1
  return ((myLine - 1) * (hFrame + yFrameGap)) + yLineShift;
}

byte Menu::valueY(byte myLine)
{
  byte hFont = 11; // высота шрифта
  byte yFontShift, yValue;
  byte yFont; // 13 = 11 (высота шрифта)  + 2 (сдвиг вниз)
  byte yLine = lineY(myLine);
  yFontShift = (hFrame - hFont) / 2; // сдвиг (shift) по 'y' вниз для шрифта внутри фрейма, в зависимости от высоты шрифта
  yFont = hFont + yFontShift;
  yValue = yLine + yFont; // расчет y-координаты значения в линии
  return yValue;          // у-координата значения для 'display.print';
}

byte Menu::valueX(float value, byte typeInt)
{
  byte xAs;
  byte xAd;
  byte xValue;
  byte x0 = 61;                                    // начальная - правая точка отсчета
  byte xAdvanceNum = 10;                           // продвижение курсора по оси 'х' до след. символа '0-9' 10 тчк "Helvetica9pt7b.h"
  byte xAdvanceSign = 6;                           // для '-' 6 тчк "Helvetica9pt7b.h"
  byte xAdvanceDot = 5;                            // для '.' 5 тчк "Helvetica9pt7b.h"
  String valueString = String(value);              // определяем класс 'String' (пишем в строку переменную)
  int stringLengthValue = valueString.length();    // определяем  длину строки методом 'length()' класса 'String'
  int valueIndexOfSign = valueString.indexOf('-'); // поиск символа '-' в строке, если '.indexOf('-')= 0' найден, если '.indexOf('-')= -1' не найден
  int valueIndexOfDot = valueString.indexOf('.');  // поиск символа '.' в строке, если '.indexOf('.')= 1' символ найден идет вторым символом (0.00), = 1, 2, 3 и тд при увеличении старших разрядов, если = -1 не найден,

  if (typeInt == 1)
  { // тип значения 'typeInt', '.' присутствует всегда, так как 'int' преобразуется во 'float'
    if (valueIndexOfSign == -1)
    { // нет '-' есть '.'
      xAs = 0;
      xAd = 0;
      stringLengthValue = stringLengthValue - 3; // '.' + '00' => 3
    }
    if (valueIndexOfSign == 0)
    { // есть '-' есть '.'
      xAs = xAdvanceSign;
      xAd = 0;
      stringLengthValue = stringLengthValue - 4; // '-' +  '.' + '00' => 4
    }
  }
  if (typeInt == 0)
  {
    if (valueIndexOfSign == -1)
    {
      if (valueIndexOfDot > 0)
      { // нет '-' есть '.'
        xAs = 0;
        xAd = xAdvanceDot;
        stringLengthValue = stringLengthValue - 1;
      }
    }
    if (valueIndexOfSign == 0)
    {
      if (valueIndexOfDot > 0)
      { // есть '-' есть '.'
        xAs = xAdvanceSign;
        xAd = xAdvanceDot;
        stringLengthValue = stringLengthValue - 2;
      }
    }
  }

  xValue = x0 - (xAdvanceNum * stringLengthValue + xAs + xAd);

  return xValue; // x-координата для 'display.print';
}

float Menu::valueMinMax(float valueFloat, float limitMinFloat, float limitMaxFloat)
{
  if (valueFloat < limitMinFloat)
    valueFloat = limitMinFloat;
  if (valueFloat > limitMaxFloat)
    valueFloat = limitMaxFloat;
  return valueFloat;
}

void Menu::fillFrame(byte heightInLines, byte myLine)
{
  byte yLine = lineY(myLine);
  byte pixelsFrame = (heightInLines - 1) + hFrame * heightInLines;
  display.fillRoundRect(xLine, yLine, wFrame, pixelsFrame, rFrame, 0);
}

void Menu::lineFrame(byte heightInLines, byte myLine)
{
  byte yLine = lineY(myLine);
  byte pixelsFrame = (heightInLines - 1) + hFrame * heightInLines;
  display.drawRoundRect(xLine, yLine, wFrame, pixelsFrame, rFrame, 1);
}

void Menu::dottedFrame(byte heightInLines, byte myLine)
{
  // высота фрейма, кратно 16 пикселам (высоты линии)
  byte yLine = lineY(myLine);
  int yLine2 = (yLine - 1) + (heightInLines - 1) + hFrame * heightInLines;
  int xLine2 = 63;
  display.drawXBitmap(xLine, yLine, frame64x1_bits, 64, 1, 1); // гор верх
  byte pixelsFrame, qBitmap, yL;
  pixelsFrame = (heightInLines - 1) + hFrame * heightInLines;
  qBitmap = pixelsFrame / 4; // количество приметивов 'frame1x2_bits'
  // вывод целого 4-ч пиксельного битмапа
  for (int i = 1; i <= qBitmap; i++)
  { // 4 тчк '_**_' приметив
    yL = yLine + (i - 1) * 4;
    display.drawXBitmap(xLine, yL, frame1x4_bits, 1, 4, 1);
    display.drawXBitmap(xLine2, yL, frame1x4_bits, 1, 4, 1);
  }
  // yLine + qBitmap * 4;//координата последнего целого 4-х пиксельного битмапа
  // Для примитива в 4 тчк (_**_) при 'pixelsFrame % 4', дополнительный вывод в ось 'y'
  // если  == 0 не выводим
  // если  == 1 не выводим
  int finishYbitmap = pixelsFrame % 4; // определяемся каким битмапом добивать
  if (finishYbitmap == 2)
  { // если  остаток от делеения 2, выводим примитива в 2 тчк (*_)
    display.drawXBitmap(xLine, yLine + qBitmap * 4, frame1x2_bits, 1, 2, 1);
    display.drawXBitmap(xLine2, yLine + qBitmap * 4, frame1x2_bits, 1, 2, 1);
  }
  if (finishYbitmap == 3)
  { // если  остаток от делеени 3, выводим примитива в 3 тчк (_*_)
    display.drawXBitmap(xLine, yLine + qBitmap * 4, frame1x3_bits, 1, 3, 1);
    display.drawXBitmap(xLine2, yLine + qBitmap * 4, frame1x3_bits, 1, 3, 1);
  }
  display.drawXBitmap(xLine, yLine2, frame64x1_bits, 64, 1, 1); // гор низ
}

void Menu::lineTitle(const char *nameLine, byte myLine)
{
  byte yChar = valueY(myLine); // у-координата 'Char', вычисляется в зависимости от 'yLine'
  byte yLine = lineY(myLine);
  display.fillRoundRect(xLine, yLine, 64, hFrame, rFrame, 1); // фот белый
  display.setTextColor(0);                                    // текст черный
  display.setCursor(xChar, yChar);
  display.print(nameLine); // Вывод на дисплей
  display.setTextColor(1); // возвращаем текст белый
}

void Menu::lineChar(const char *nameLine, byte myLine)
{
  byte yChar = valueY(myLine);                              // у-координата 'Char', вычисляется в зависимости от 'yLine'
  display.setCursor(xChar, yChar), display.print(nameLine); // Вывод на дисплей
}

void Menu::lineCharFrame(const char *nameLine, byte myLine)
{
  // byte yChar = valueY (myLine);//у-координата 'Char', вычисляется в зависимости от 'yLine'
  if (myLine == selectLine)
  { // выделение рамкой при совпадении текущей и моей 'линии' меню
    lineFrame(1, myLine);
  }
  // display.setCursor(xChar, yChar), display.print(nameLine);//Вывод на дисплей
  lineChar(nameLine, myLine);
}

void Menu::lineBitmapFrame(const unsigned char *nameBitmap, byte myLine)
{
  lineBitmap(nameBitmap, 4, myLine);
  if (myLine == selectLine)
  { // выделение рамкой при совпадении текущей и моей 'линии' меню
    lineFrame(1, myLine);
  }
}

int Menu::lineChangeInt(struct button *p_button, int valueInt, int stepInt, int limitMinInt, int limitMaxInt, byte myLine)
{
  // вывод изменённого значения в соответствии с установленным шагом и границами
  if (myLine == selectLine)
  {
    // Уменьшение значения
    if (p_button->Decr == 0)
    { // Фиксируем нажатие кнопки
      if (!flagDecrValue && (millis() - pressedMomentDecr) > 50)
      { // Фиксируем короткое нажатие кнопки
        valueInt -= stepInt;
        // SerialUSB.print("Short  press key: valueInt = "); SerialUSB.println(valueInt);
        flagDecrValue = 1;
        flagDecrValueLong = 0;
        pressedMomentDecr = millis();
      }
      if (!flagDecrValueLong && (millis() - pressedMomentDecr) > 1500)
      { // Фиксируем длинное нажатие кнопки
        while (!p_button->Decr)
        {                      //... цикличное изменение пока нажата кнопка...
          valueInt -= stepInt; //... изменение значения
          valueInt = valueMinMax(valueInt, limitMinInt, limitMaxInt);
          display.setCursor(valueX(valueInt, 1), valueY(myLine));
          display.print(valueInt); //<- была ошибка 'valueY (Menu::myLine)' вместо 'Menu::valueY (myLine)'
          // SerialUSB.print("Long  press key: valueInt = "); SerialUSB.println(valueInt);
          return valueInt;
        }
        flagDecrValueLong = 1;
      }
    }
    else
    {
      flagDecrValue = 0;
      pressedMomentDecr = millis();
    } // Фиксируем отпускание кнопки

    // Увеличение значения
    if (p_button->Incr == 0)
    { // Фиксируем нажатие кнопки
      if (!flagIncrValue && (millis() - pressedMomentIncr) > 50)
      { // Фиксируем короткое нажатие кнопки
        valueInt += stepInt;
        // SerialUSB.print("Short  press key: valueInt = "); SerialUSB.println(valueInt);
        flagIncrValue = 1;
        flagIncrValueLong = 0;
        pressedMomentIncr = millis();
      }
      if (!flagIncrValueLong && (millis() - pressedMomentIncr) > 1500)
      { // Фиксируем длинное нажатие кнопки
        while (!p_button->Incr)
        {                      //... цикличное изменение пока нажата кнопка...
          valueInt += stepInt; //... изменение значения
          valueInt = valueMinMax(valueInt, limitMinInt, limitMaxInt);
          display.setCursor(valueX(valueInt, 1), valueY(myLine));
          display.print(valueInt);
          // SerialUSB.print("Long  press key: valueInt = "); SerialUSB.println(valueInt);
          return valueInt;
        }
        flagIncrValueLong = 1;
      }
    }
    else
    {
      flagIncrValue = 0;
      pressedMomentIncr = millis();
    } // Фиксируем отпускание кнопки

    valueInt = valueMinMax(valueInt, limitMinInt, limitMaxInt);
  }
  // Вывод на дисплей
  display.setCursor(valueX(valueInt, 1), valueY(myLine));
  display.print(valueInt);
  // SerialUSB.print(xInt),SerialUSB.print(yInt), SerialUSB.print(valueInt);
  return valueInt;
}

void Menu::lineInt(int valueInt, byte myLine)
{
  display.setCursor(valueX(valueInt, 1), valueY(myLine));
  display.print(valueInt);
}

float Menu::lineChangeFloat(struct button *p_button, float valueFloat, float stepFloat, float limitMinFloat, float limitMaxFloat, byte myLine)
{
  byte signApoint = 2; //'2'- количество знаков после точки во float
  if (myLine == selectLine)
  {
    // Уменьшение значения
    if (p_button->Decr == 0)
    { // Фиксируем нажатие кнопки
      if (!flagDecrValue && (millis() - pressedMomentDecr) > 50)
      { // Фиксируем короткое нажатие кнопки
        valueFloat -= stepFloat;
        // SerialUSB.print("Short  press key: valueFloat = "); SerialUSB.println(valueFloat);
        flagDecrValue = 1;
        flagDecrValueLong = 0;
        pressedMomentDecr = millis();
      }
      if (!flagDecrValueLong && (millis() - pressedMomentDecr) > 1500)
      { // Фиксируем длинное нажатие кнопки
        while (!p_button->Decr)
        {                          //... цикличное изменение пока нажата кнопка...
          valueFloat -= stepFloat; //... изменение значения
          valueFloat = valueMinMax(valueFloat, limitMinFloat, limitMaxFloat);
          display.setCursor(valueX(valueFloat, 0), valueY(myLine));
          display.print(valueFloat, signApoint);
          // SerialUSB.print("Long  press key: valueFloat = "); SerialUSB.println(valueFloat);
          return valueFloat;
        }
        flagDecrValueLong = 1;
      }
    }
    else
    {
      flagDecrValue = 0;
      pressedMomentDecr = millis();
    } // Фиксируем отпускание кнопки

    // Увеличение значения
    if (p_button->Incr == 0)
    { // Фиксируем нажатие кнопки
      if (!flagIncrValue && (millis() - pressedMomentIncr) > 50)
      { // Фиксируем короткое нажатие кнопки
        valueFloat += stepFloat;
        // SerialUSB.print("Short  press key: valueFloat = "); SerialUSB.println(valueFloat);
        flagIncrValue = 1;
        flagIncrValueLong = 0;
        pressedMomentIncr = millis();
      }
      if (!flagIncrValueLong && (millis() - pressedMomentIncr) > 1500)
      { // Фиксируем длинное нажатие кнопки
        while (!p_button->Incr)
        {                          //... цикличное изменение пока нажата кнопка...
          valueFloat += stepFloat; //... изменение значения
          valueFloat = valueMinMax(valueFloat, limitMinFloat, limitMaxFloat);
          display.setCursor(valueX(valueFloat, 0), valueY(myLine));
          display.print(valueFloat, signApoint);
          // SerialUSB.print("Long  press key: valueFloat = "); SerialUSB.println(valueFloat);
          return valueFloat;
        }
        flagIncrValueLong = 1;
      }
    }
    else
    {
      flagIncrValue = 0;
      pressedMomentIncr = millis();
    } // Фиксируем отпускание кнопки
    valueFloat = valueMinMax(valueFloat, limitMinFloat, limitMaxFloat);
  }
  // Вывод на дисплей
  display.setCursor(valueX(valueFloat, 0), valueY(myLine));
  display.print(valueFloat, signApoint);
  return valueFloat;
}

void Menu::lineFloat(float valueFloat, byte myLine)
{
  byte signApoint = 2; //'2'- количество знаков после точки во float
  display.setCursor(valueX(valueFloat, 0), valueY(myLine));
  display.print(valueFloat, signApoint);
}

void Menu::lineTiltBar(int rollValue, int tiltCritic, byte myLine)
{
  byte yTilt = (valueY(myLine)) - 6; // размещение у верхней границы линии
  byte xTilt = 0;
  int xBubble;                               // x-коорд
  byte wBubble = 8;                          // Ширина
  byte startBubble = (wFrame - wBubble) / 2; // Левый край пузырика

  if (rollValue == 0)
  {
    xBubble = startBubble;
  }
  else if (rollValue < 0 || rollValue > 0)
  {
    xBubble = startBubble - rollValue;
  }
#if 0                                                          // '1' для длинной шкала
    display.drawXBitmap(xTilt, yTilt, scale64x7_bits, 64, 7, 1); // шкала завала
    byte low = marginBubble;                                     // Нижний придел шкалы (отступ от края шкала) - для длинной шкала
    byte marginBubble = 3;                                       // Отступ от края границы экрна
    byte high = wFrame - wBubble - marginBubble;                 // Верхний придел шкалы - для длинной шкала
#else                                                          // для короткой шкала
  display.drawXBitmap(xTilt, yTilt, scale64x9_bits, 64, 9, 1); // шкала завала
  byte low = 23;
  byte high = 33;
#endif
  // ограничение движения пузырика (bubble) в пределах шкалы
  // xBubble = constrain(xBubble, low, high);//фукция ардуино
  // #define constrain(amt,low,high) ((amt)<(low)?(low):((amt)>(high)?(high):(amt)))//в либе Arduino.h // её дефайн
  // текущее = если текущее < нижнего, то нижняя, иначе (если текущее > верхнего, то верхняя, иначе текущее)
  xBubble = (xBubble) < (low) ? (low) : ((xBubble) > (high) ? (high) : (xBubble));
  // Условие для пояления контурного пузырика (когда превышает критическое значение завала)
  if (rollValue > tiltCritic || rollValue < -tiltCritic)
  {
    display.drawRoundRect(xBubble, yTilt + 1, wBubble, 7, 0, 1);
    display.fillRoundRect(xBubble + 1, yTilt + 2, wBubble - 2, 5, 0, 0);
  }
  else
  {
    display.fillRoundRect(xBubble, yTilt + 1, wBubble, 7, 0, 1);
  }
}

//<-- Надо привести к одной функции для размещения Bitmap
// размер можно задавать
void Menu::lineSens(const unsigned char *nameBitmap, byte xBitmap, byte wBitmap, byte hBitmap, byte myLine)
{
  byte ySens = (valueY(myLine)) - 6; // размещение у верхней границы линии
  byte xSens = xBitmap;
  display.drawXBitmap(xSens, ySens, nameBitmap, wBitmap, hBitmap, 1);
}
// для размера 13x13
void Menu::lineBitmap(const unsigned char *nameBitmap, byte xBitmap, byte myLine)
{
  byte yLine = lineY(myLine);                                             //'(hFrame+1)' +1 - это зазар к последующей линии
  byte yBitmapShift = 2;                                                  // 2 сдвиг (shift) по 'y' вниз для Bitmap
  byte yBitmap = yLine + yBitmapShift;                                    // +2 по 1 пикселу вокруг 'bitmap'
  byte hBitmap = 13;                                                      // высота иконки 'Bitmap'
  byte wBitmap = 13;                                                      // ширина иконки 'Bitmap' <- для стрелки было 10, для иконки 13
  display.drawXBitmap(xBitmap, yBitmap, nameBitmap, wBitmap, hBitmap, 1); // вывод 'bitmap'
}
// для треуголника указывающего направление гориз/верт поправки
void Menu::lineBitmapTr(const unsigned char *nameBitmap, byte myLine)
{
  byte yLine = lineY(myLine);                                       //'(hFrame+1)' +1 - это зазар к последующей линии
  byte yBitmapShift = 4;                                            // сдвиг (shift) по 'y' вниз для Bitmap
  byte yBitmap = yLine + yBitmapShift;                              //  по yBitmapShift пикселов вокруг 'bitmap'
  byte hBitmap = 7;                                                 // высота иконки 'Bitmap'
  byte wBitmap = 7;                                                 // ширина иконки 'Bitmap'
  display.drawXBitmap(4, yBitmap, nameBitmap, wBitmap, hBitmap, 1); // вывод 'bitmap'
}
//<--

void Menu::lineExit(byte myLine)
{
  byte yTr1, yTr2, yTr3, xTr1, xTr2, xTr3;
  byte xTriangle = 4; // смещение 'x' для T1
  byte yTrShift = 2;  // сдвиг по 'y' внутри фрейма, верхнего угла треуголника (зазор)
  byte yLine = lineY(myLine);
  float aTriangle = (hFrame - 2 * yTrShift) - 1; // сторона равнобедренного треугольника относительно высоты фрейма
  float hTriangle = aTriangle * sqrt(3) / 2;     // высота равнобедренного треугольника
  yTr1 = (yLine + hFrame / 2);                   //'y'  для T1
  yTr2 = yLine + yTrShift;                       // смещение 'y' для T2
  yTr3 = yTr2 + byte(aTriangle);                 //'y' для T3
  xTr1 = xLine + xTriangle;                      //'x' относительно смещения для T1
  xTr2 = xTr1 + byte(hTriangle);
  xTr3 = xTr2;
  if (myLine == selectLine)
  {
    lineFrame(1, myLine);
    display.fillTriangle(xTr1, yTr1, xTr2, yTr2, xTr3, yTr3, 1);
  }
  dottedFrame(1, myLine);
  display.drawTriangle(xTr1, yTr1, xTr2, yTr2, xTr3, yTr3, 1);
}

int Menu::lineClock(struct button *p_button, const unsigned char *nameBitmap, byte clockH, byte inverseDir, byte myLine)
{
  int x = 44; // х-центр циферблата 42
  int y;      // y-центр циферблата
  y = lineY(myLine) + 17;

  int r = 15;    // r - радиус циферблата и вершина риски и центральной точки стрелки 18
  int direction; // направление для расчета напраления Wind = -1 (СО ЗНАЧЕНИЯ), для Targe = 1 (НА ЗНАЧЕНИЕ)

  if (myLine == selectLine)
  {
    lineFrame(2, myLine); // когда выделенна, отображение блока рамкой
    // display.drawCircle(x, y, r+1, 1);//отображение окружность циферблата
    // управление положением стрелкой
    if (p_button->Decr == 0 && flagDecrClockH == 0)
    {
      clockH -= 1;
      flagDecrClockH = 1;
    }
    if (p_button->Decr == 1 && flagDecrClockH == 1)
    {
      flagDecrClockH = 0;
    }
    if (p_button->Incr == 0 && flagIncrClockH == 0)
    {
      clockH += 1;
      flagIncrClockH = 1;
    }
    if (p_button->Incr == 1 && flagIncrClockH == 1)
    {
      flagIncrClockH = 0;
    }
    // ограничение значений для положения стрелки с 1-12 ч.
    if (clockH < 1)
    {
      clockH = 12;
    }
    if (clockH > 12)
    {
      clockH = 1;
    }
  }
  display.drawXBitmap(4, y - 13, nameBitmap, 13, 13, 1); // отображение иконки (ветер/цель) 13x13 px

  // отображение 12 мелких рисок
  for (float risk = 0; risk <= 11; risk++)
  {
    float xr = sin(risk * 2 * M_PI / 12);                                             // 0ч - 0
    float yr = cos(risk * 2 * M_PI / 12);                                             // 0ч - 1
    display.writeLine(x + (r - 2) * xr, y - (r - 2) * yr, x + r * xr, y - r * yr, 1); // рисуем каждую риску, длиной 2 тчк
    // display.drawPixel(x + r * xr , y - r * yr, 1); //точки по окружности
  }
  // отображение 4 крупных рисок
  for (float risk = 0; risk <= 3; risk++)
  {
    float xr = sin(risk * 2 * M_PI / 4);                                              // 0ч - 0
    float yr = cos(risk * 2 * M_PI / 4);                                              // 0ч - 1
    display.writeLine(x + (r - 5) * xr, y - (r - 5) * yr, x + r * xr, y - r * yr, 1); // рисуем каждую риску, длиной 6 тчк
  }
  /** Схема расположения точек, для вывода наконечника стрелки:
  //         p2
  //         *
  //        /|\
  //       / | \
  //      *__|__*
  //    p1   |   p3
  //         |
  //         |
  */
  if (inverseDir == 1)
  {
    direction = -1;
  } // для расчета напраления Wind (СО ЗНАЧЕНИЯ)
  if (inverseDir == 0)
  {
    direction = 1;
  } // для расчета Targe (НА ЗНАЧЕНИЕ)
  // координаты для точки 'p1'
  float x1 = direction * sin((clockH - 2) * 2 * M_PI / 12); // со смещением - (перед часовым направлением)
  float y1 = direction * cos((clockH - 2) * 2 * M_PI / 12); // со смещением - (перед часовым направлением)
  // координаты для точки 'p2' - кончика стрелки перемещающейся по кругу
  float x2 = direction * sin(clockH * 2 * M_PI / 12); // часовое направление
  float y2 = direction * cos(clockH * 2 * M_PI / 12); // часовое направление
  // координаты для точки 'p3'
  float x3 = direction * sin((clockH + 2) * 2 * M_PI / 12); // со смещением + (за часовым направлением)
  float y3 = direction * cos((clockH + 2) * 2 * M_PI / 12); // со смещением + (за часовым направлением)
  // наконечник стрелки с гранью 10 px
  display.fillTriangle(x + (r - 10) * x1, y - (r - 10) * y1, x + r * x2, y - r * y2, x + (r - 10) * x3, y - (r - 10) * y3, 1);
  // ось проходящая через центр длиной два радиуса (2*r)
  display.writeLine(x + r * x2, y - r * y2, x - r * x2, y + r * y2, 1);

  // центровка вывода значения направления (под иконкой ветер/цель)
  byte xDir;
  if (clockH < 10)
  {
    xDir = 5;
  }
  else
  {
    xDir = 3;
  }
  display.setCursor(xDir, y + 13), display.print(clockH);

  return clockH;
}

byte Menu::trg(byte triger, byte eventTriger, byte valueTriger)
{
  if (eventTriger == valueTriger && flagTriger == 0)
  { // если событие произошло и оно разрешенно, то ...
    triger = !triger;
    flagTriger = 1; // инвертируем и запрещаем дальнейшее изменение
  }
  if (eventTriger == !valueTriger && flagTriger == 1)
  {                 // если событие не произошло и оно запрещенно, то ...
    flagTriger = 0; // даем разрешение для приема следующего события
  }
  return triger;
}

void Menu::delay_ms(unsigned long myDelay)
{                                           // из либы BMP085
  unsigned long delay = millis() + myDelay; // количество миллисекунд с момента старта + установленная задержка
  while (millis() < delay)
  {
  } // цикл крутится пока не выберет задержку
}
