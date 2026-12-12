/* Библиотека меню для калькулятора */

#ifndef _Menu_h_
#define _Menu_h_

#include <Arduino.h>
#include <SPI.h> //SPI Master library for Arduino Zero.
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <icns.h>           //иконки 'bitmap'
#include <Helvetica9pt7b.h> //h => ('A-Z' 13 тчк, '0-9' 12 тчк, 'a-z' 10-13 тчк)
                            //до след. символа по оси х ('0-9' 10 тчк, '.' 5 тчк, '-' 6 тчк)

// инициализация дисплея
#define OLED_MOSI 9
#define OLED_CLK 10
#define OLED_DC 11
#define OLED_CS 12
#define OLED_RESET 13

/** Пины для меню и инициализации в `setupButton` **/
enum pinMenu
{
  pRight = 0, // p "ВПРАВО"
  pLeft = 1,  // p "ВЛЕВО"
  pSetup = 2, // p "Установки"
  // pWind = 3,     //p "Ветер"
  // pTarget = 4,   //p "Цель
  pBc = 5,   // p "ВС"
  pUse = 6,  // p "ВВОДА"
  pUp = 7,   // p "ВВЕРХ"
  pDown = 8, // p "ВНИЗ"
};
/** Управление меню **/
struct button
{
  byte Use;  // выбор пользователя
  byte Up;   // вверх по меню
  byte Down; // вниз по меню
  byte Decr; // уменьшение значения
  byte Incr; // увеличение значения
};

class Menu
{
public:
  // изменяю/использую в main.cpp
  byte yLineShift = 0; // сдвиг у-координаты для последующих линий меню 'Line'
  byte hFrame = 17;    // высота фрейма (подложки+обводка), hFrame = 1(рамка)+1(зазор)+13(hFont)+1(зазор)+1(рамка)
  Menu();
  //******************************************************************************
  //  Секция Терминал
  //******************************************************************************

  /**
   * [beginTrm - инициализация oled в режиме терминала]
   * @еxample
   */
  bool beginTrm();
  bool beginCalibrtnTrm();
  /**
   * [clearTrm - очистить буфер Trm]
   * @еxample clearTrm
   */
  void clearTrm();
  /**
   * [printlnStrTrm - вывод Str с переносом строки]
   * @param  *str          [строка]
   * @еxample
   */
  void printlnStrTrm(const char *str);
  /**
   * [printStrTrm - вывод Str без переноса строки]
   * @param  *str          [строка]
   * @еxample
   */
  void printStrTrm(const char *str);
  /**
   * [printlnIntTrm - вывод Int с переносом строки]
   * @param  value          [значение]
   * @еxample
   */
  void printlnIntTrm(int value);
  /**
   * [printIntTrm - вывод Int без переноса строки]
   * @param  value          [значение]
   * @еxample
   */
  void printIntTrm(int value);
  /**
   * [fillRectTrm - затирка строки]
   * @param  x          [координата x для затирки]
   * @param  w          [ширина w затирки]
   * @еxample
   */
  void fillRectTrm(int x, int w);
  void fillRect(int x, int y, int w, int h);
  /**
   * [lineBarsTrm - линия формирующая прогресcБара]
   * @param  x          [координата x прогресcБара]
   * @param  w          [ширина w прогресcБара]
   * @param  color      [0 - позитив, 1 - негатив]
   * @еxample
   */
  void lineBarsTrm(int x, int w, int color);
  /**
   * [progressBars -  Вывод прогресса калибровки, при достижении
   *                  конца строки (counterReady == 127) прогресс уменьшается]
   * @param  zeroCounter          [обнуления progressBar]
   * @еxample
   */
  void progressBar(int zeroCounter);
  /**
   * [setXCursorTrm - затирка строки]
   * @param  x          [координата x для установки курсора]
   * @еxample
   */
  void setXCursorTrm(byte x);
  /**
   * [messageTrm - вывод сообщения в ту-же строку с удалением предыдущей информации]
   *
   * @param  *str          [строка]
   * @param  pause         [длительность отображения]
   */
  void messageTrm(const char *str, unsigned long pause);
  /**
   * [messagelnTrm - вывод сообщения c переносом строки]
   *
   * @param  *str          [строка]
   * @param  pause         [длительность задержки вывода следующей строки]
   */
  void messagelnTrm(const char *str, unsigned long pause);
  /**
   * [messageStrIntTrm - вывод сообщения из Str и Int без переносом строки]
   *
   * @param  *str          [строка]
   * @param  value         [значение]
   */
  void messageStrIntTrm(const char *str, int value);
  /**
   * [messagelnStrIntTrm - вывод сообщения из Str и Int c переносом строки]
   *
   * @param  *str          [строка]
   * @param  value         [значение]
   */
  void messagelnStrIntTrm(const char *str, int value);

  //******************************************************************************
  //  Секция Меню
  //******************************************************************************

  /**
   * [beginMenu - установки oled для отображения меню]
   * @еxample beginOled
   */
  bool beginMenu();

  /**
   * [runOled - запись в буфер информации - вывод на OLED]
   * @еxample runOled
   */
  void runMenu();

  byte readPin(int);
  /**
   * [controlButon - структура управление меню]
   * @еxample .setupButon(control)
   */
  void controlButon(struct button *);
  /**
   * Баг в применении!!!
   * Если, в меню `Setup` выбираем подменю `Sensor` нажатием `Use`, и если на странице `Sensor`
   * первой активной линией стоит изменение так-же нажатием `Use`, то произойдет изменение автоматом,
   * что не соответствует логике работы.
   *
   * [updateLineUse       - при нажатие на кнопку 'Use' МНОГКРАТНО изменяет внутреннее значение
   *                        в соответсвии с которым возвращает значения линии на которой произошло нажатие,
   *                        или возвращает значени '0']
   * @еxample updateLineUse
   * @return [возвращает значение равное 'selectLine']
   */
  int updateLineUse(struct button *);

  /**
   * [resetInput - пометить все кнопки как 'только что нажатые',
   *  чтобы при входе на экран с зажатой кнопкой не срабатывало
   *  авто-нажатие Use / Up / Down / Incr / Decr.
   *  Вызывается из outputDisplay() при смене экрана.]
   */
  void resetInput();

  /**
   * [updateLineState  - при нажатие на кнопку 'Incr' -> '1'/'Decr'-> '0']
   * @еxample onOffIMU = Motion.lineState(&controlMotion, onOffIMU, 2);
   *
   * @param  valueState              [переменная изменяемого значения]
   * @return [возвращает значение 'Incr' -> '1'/'Decr'-> '0' для значения valueState]
   */
  bool lineState(struct button *p_button, int valueState, byte myLine);

  /**
   * [activeLines - При заданном количестве линий меню 'nameLine' и из них изменяемых/рабочих 'workLine'
   *                управлением ВВЕР/ВНИЗ переходит по рабочим линиям меню, не выходя за их пределы]
   *
   * @method - Определяем кол-во активных линий меню из указанных в linesWork = четыре -> 3,4,6,7
   * int linesKey[4] = {3,4,6,7};  [определяем линии меню {3,4,6,7} из 7 возможных,
   *                                исходя из дизайна интерфейса (разрешение экрана, размер шрифтов и тд)]
   * key.activeLines(linesKey,2);  [определяем изменяемые/рабочие линии, их три -> 3,4,6]
   *
   * @param  *menuLine             [массив c перечисленными номерами линий меню, из 7 возможных]
   * @param  workLine              [количество изменяемых/рабочих линий меню с '0' до 'workLine - 1']
   * @return selectLine            [линия меню на которой находимся, из ограниченных 'workLine']
   */
  int activeLines(struct button *, int *menuLine, byte workLine);

  /**
   * [lineTitle - Вывод ИНВЕРСИЕЙ символов в заданную линию меню]
   *
   * @method Setup.lineTitle("SETUP", 1)
   * @param  *nameLine             [символы]
   * @param  myLine                [линия меню в которую выводится]
   */
  void lineTitle(const char *nameLine, byte myLine);

  /**
   * [lineChar - Вывод символов с выравниванием слева в заданную линию меню]
   *
   * @method Senser.lineChar("C", 3)
   * @param  *nameLine             [символы]
   * @param  myLine                [линия меню в которую выводится]
   */
  void lineChar(const char *nameLine, byte myLine);

  /**
   * [lineCharFrame - Вывод символов с выравниванием слева в заданную линию меню и
   *                  выделение рамкой при совпадении текущей и 'myLine' линии меню]
   *
   * @method work.lineCharFrame("ml", 3)
   * @param  *nameLine             [символы]
   * @param  myLine                [линия меню в которую выводится]
   */
  void lineCharFrame(const char *nameLine, byte myLine);

  /**
   * Для lineChangeInt и lineChangeFloat:
   *
   * Pаменил  в while(!controlDecr) ... в  display.setCursor(Menu::valueX (valueInt,1), #Menu::valueY (myLine)#)
   * Разделить математику и вывод на дисплей, те инкремент в цикле должен не в циклу использовать display.
   * а передоваться на вывод в отдельную функцию, УБРАТЬ повторяющийся код в общую функцию
   * или выводить значение valueInt из while() испольуя в цикле указатель на значение
   *
   * [lineChangeInt - При нахождении на выбранной линии меню 'myLine == selectLine' и нажатие кнопок 'ВЛЕВО'/'ВПРАВО'
   *                  возвращает измененное значения 'int' с определенным шагом, в заданном диапазоне и
   *                  выравнивание по правому краю]
   *
   * @method spWind = work.lineChangeInt(spWind, 1, 0, 30, 6)
   * @param  valueInt              [переменная изменяемого значения]
   * @param  stepInt               [шаг]
   * @param  limitMinInt           [минимальное значение]
   * @param  limitMaxInt           [максимальное значение]
   * @param  myLine                [линия меню в которую выводится]
   * @return                       [вывод знаячени 'int' в заданную линию с заданными параметрами]
   */
  int lineChangeInt(struct button *, int valueInt, int stepInt, int limitMinInt, int limitMaxInt, byte myLine);

  /**
   * [lineChangeFloat - При нахождении на выбранной линии меню 'myLine == selectLine' и нажатие кнопок 'ВЛЕВО'/'ВПРАВО'
   *                    возвращает измененное значения 'float' с определенным шагом, в заданном диапазоне и
   *                    выравнивание по правому краю]
   *
   * @method spWind = work.lineChangeInt(spWind, 1, 0, 30, 6)
   * @param  valueFloat            [переменная изменяемого значения]
   * @param  stepFloat             [шаг]
   * @param  limitMinFloat         [минимальное значение]
   * @param  limitMaxFloat         [максимальное значение]
   * @param  myLine                [линия меню в которую выводится]
   * @return                       [вывод знаячени 'float' в заданную линию с заданными параметрами]
   */
  float lineChangeFloat(struct button *, float valueFloat, float stepFloat, float limitMinFloat, float limitMaxFloat, byte myLine);

  /**
   * [lineInt  вывод значения Int в заданную линию]
   *
   * @param  valueInt              [значение Int]
   * @param  myLine                [линия в которую выводится]
   */
  void lineInt(int valueInt, byte myLine);

  /**
   * [lineFloat  вывод значения Float в заданную линию]
   *
   * @param  valueFloat           [значение Float]
   * @param  myLine               [линия в которую выводится]
   */
  void lineFloat(float valueFloat, byte myLine);

  /**
   * [lineBitmap - Вывод Bitmap в 'myLine' линии меню, обратить внимание на позиционирование
   *               иконки в линии относительно её размера]
   *
   * @method work.lineBitmap (gr_bits, 18, 7)
   * @param  *nameBitmap          [указатель на Bitmap]
   * @param  xBitmap              [x-координата линии меню]
   * @param  myLine               [линия в которую выводится]
   */
  void lineBitmap(const unsigned char *nameBitmap, byte xBitmap, byte myLine);

  void lineBitmapTr(const unsigned char *nameBitmap, byte myLine);

  /**
   * [lineBitmapFrame - Вывод Bitmap c выделением рамкой при совпадении текущей и 'myLine' линии меню]
   *
   * @method work.lineBitmapFrame(umc_bits, 7)
   * @param  *nameBitmap          [указатель на Bitmap]
   * @param  myLine               [линия в которую выводится]
   */
  void lineBitmapFrame(const unsigned char *nameBitmap, byte myLine);

  /**
   * [lineRollBar  вывод шкалы завала]
   *
   * @param  rollValue           [(˚) крен винтовки (угол roll)]
   * @param  tiltCritic          [(˚) критичный крен винтовки]
   * @param  myLine              [линия со шкалой]
   */
  void lineTiltBar(int rollValue, int tiltCritic, byte myLine);

  /**
   * [lineSens  вывод Bitmap-а]
   *
   * @param  nameBitmap       [имя]
   * @param  xBitmap          [х-ккордината]
   * @param  wBitmap          [ширина]
   * @param  hBitmap          [высота]
   * @param  myLine           [линия со шкалой]
   */
  void lineSens(const unsigned char *nameBitmap, byte xBitmap, byte wBitmap, byte hBitmap, byte myLine);

  /**
   * [lineFrame  вывод 'фрейма линией' определенной высоты]
   *
   * @method lineFrame
   * @param  heightInLines      [высота в линиях] heightInLines
   * @param  myLine             [линия с которой выводится]
   */
  void lineFrame(byte heightInLines, byte myLine);

  /**
   * [dottedFrame  вывод 'фрейма пунктиром' определенной высоты]
   *
   * @method dottedFrame
   * @param  heightInLines      [высота в линиях]
   * @param  myLine             [линия с которой выводится]
   */
  void dottedFrame(byte heightInLines, byte myLine);

  /**
   * [lineClock Отображает иконку (ветер/цель), направление (ветер/цель)]
   *
   * @method lineClock
   * @param  nameBitmap         [иконка (ветер/цель) 'bitmap' 13x13 px]
   * @param  _clockH            [направление (ветер/цель)]
   * @param  _inverseDir        [придание стрелки противоположного направления, для ветра WIND = 1 (СО ЗНАЧЕНИЯ), для TARGET = 0 (НА ЗНАЧЕНИЕ)]
   * @param  _myLine            ['моя' линия меню]
   * @return                    [значение напрвления (ветер/цель)]
   */
  int lineClock(struct button *, const unsigned char *nameBitmap, byte clockH, byte inverseDir, byte myLine);

  /**
   * [trg  фиксация назначенного события]
   * Пример: при нажатие 'USE' на 'линии меню = 3'  'sensorOnOff' => '1':
   *         sensorOnOff = Setup.triger(sensorOnOff, lineUse, 3);
   *
   * @method trg
   * @param  triger             [начальное значение тригера ='0']
   * @param  eventTriger        [событие]
   * @param  valueTriger        [значение с которым сравнивается событие]
   * @return                    [возвращает значение тригера '= 0' событие не произошло, '= 1' событие произошло]
   */
  byte trg(byte triger, byte eventTriger, byte valueTriger);

  void delay_ms(unsigned long myDelay);

  //<-- Не использую в программе
  /**
   * [lineExit - вывод линии Exit]
   * @method lineExit
   * @param  LineExit           [линия Exit]
   */
  void lineExit(byte LineExit);

  /**
   * [fillFrame  вывод 'фрейма заливкой' определенной высоты]
   *
   * @method fillFrame
   * @param  heightInLines     [высота в линиях] heightInLines
   * @param  myLine            [линия с которой выводится]
   */
  void fillFrame(byte heightInLines, byte myLine);
  //--> Не использую в программе

protected:
  int numberLine = 0; // номера линии меню из изменяемых/рабочих заданных 'workLine'
  int selectLine = 0; // получаемая линия меню, перебором 'ВВЕРХ/ВНИЗ' и определается методом '.activeLines'
  byte xLine = 0;     // x-координата в 'Line', по умолчанию, без отступа = 0
  byte wFrame = 64;   // ширина рамки
  byte rFrame = 1;    // скругление рамки
  byte xChar = 3;     // x-координата 'Char' сдвиг в подложке от края
  byte xBitmap = 3;   // x-координата 'Bitmap'
  byte use, flagUse, flagTriger;
  byte incr = 1;
  byte flagIncr, flagDecr;
  byte state = 1, flagIncrS, flagDecrS; // флаги для updateLineState
  byte flagDecrMove, flagIncrMove;
  byte flagDecrClockH, flagIncrClockH;
  byte flagDecrValue, flagDecrValueLong, flagIncrValue, flagIncrValueLong; //+
  unsigned long pressedMomentDecr, pressedMomentIncr;

  /**
   * [lineY  расчет y-координаты для линии меню]
   *
   * @method lineY
   * @param  myLine           [номер линии меню, начиная с '1']
   * @return                  [y-координата линии меню]
   */
  byte lineY(byte myLine);

  /**
   * [valueY  расчет y-координаты значения для 'display.print']
   *
   * @method valueY
   * @param  myLine           [номер линии в которой выводтся значение]
   * @return                  [y-координата для 'display.print']
   */
  byte valueY(byte myLine);

  /**
   * [valueX  расчет x-координаты значения для 'display.print']
   *
   * @method Menu::valueX
   * @param  value            [значение 'int' или 'float']
   * @param  typeInt          [определить тип, для 'int' = 1, для 'float' = 0]
   * @return                  [x-координата для 'display.print']
   */
  byte valueX(float value, byte typeInt);

  /**
   * [valueMinMax  получение значения в заданном диапазоне]
   *
   * @method valueMinMax
   * @param  valueFloat       [значение]
   * @param  limitMinFloat    [минимальное значение]
   * @param  limitMaxFloat    [максимальное значение]
   * @return                  [значение в заданном диапазоне]
   */
  float valueMinMax(float valueFloat, float limitMinFloat, float limitMaxFloat);
};

#endif
