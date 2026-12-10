// Пример 5: возможности текста - размеры, стили, выравнивание, перенос, бегущая строка, прокрутка.
#include <razeOLED.h>

razeOLED oled;

const char LONG_TEXT[] =
  "Длинный текст сам переносится по словам, а кнопками (здесь - таймером) его можно листать вверх и вниз. "
  "Библиотека работает без Adafruit_GFX и поддерживает русский язык.";

void setup() {
  Serial.begin(115200);
  if (!oled.begin(21, 22)) { Serial.println("OLED не найден"); while (true) delay(1000); }
}

void loop() {
  // --- стили и выравнивание ---
  oled.clear();
  oled.setCursor(0, 0);
  oled.setBold(true);      oled.println("Жирный");        oled.setBold(false);
  oled.setUnderline(true); oled.println("Подчёркнутый");  oled.setUnderline(false);
  oled.setStrike(true);    oled.println("Зачёркнутый");   oled.setStrike(false);
  oled.printCentered("по центру", 40);
  oled.printRight("справа", 52);
  oled.display();
  delay(2500);

  // --- перенос по словам ---
  oled.clear();
  oled.setCursor(0, 0);
  oled.printWrapped(LONG_TEXT);
  oled.display();
  delay(3000);

  // --- просмотр длинного текста: viewText(текст, с какой строки показывать) ---
  int lines = oled.lineCount(LONG_TEXT);
  for (int top = 0; top <= lines - 8 && lines > 8; top++) {
    oled.viewText(LONG_TEXT, top);
    delay(700);
  }

  // --- бегущая строка (блокирующая): y, текст, задержка мс, сколько раз ---
  oled.clear();
  oled.marquee(28, "Бегущая строка на русском языке * razeOLED *", 12, 1);

  // --- автопрокрутка вверх, когда текст доходит до низа экрана ---
  oled.setOverflow(RO_SCROLL);
  oled.clear();
  oled.setCursor(0, 0);
  for (int i = 1; i <= 14; i++) {
    oled.print("Строка номер "); oled.println(i);
    oled.display();
    delay(250);
  }
  oled.setOverflow(RO_CLIP);   // вернуть обычный режим (текст ниже экрана обрезается)
  delay(1000);
}
