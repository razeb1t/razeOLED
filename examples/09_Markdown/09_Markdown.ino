// Пример 9: markdown - жирный, курсив, зачёркнутый, код, заголовки, списки, линия, формулы.
// Включается одной строкой: setMarkdown(true). Формулы в $...$ работают рядом с markdown.
#include <razeOLED.h>

razeOLED oled;

const char TEXT[] =
  "# Заголовок\n"
  "Это **жирный** текст, это *курсив*, это ~~зачёркнутый~~ и `код`.\n"
  "- первый пункт\n"
  "- второй пункт\n"
  "  - вложенный\n"
  "---\n"
  "> Цитата\n"
  "Корни: $x=\\frac{-b\\pm\\sqrt{D}}{2a}$ и [ссылка](http://example.com).\n"
  "Звёздочку можно экранировать: \\*вот так\\*.";

// Показывает страницу, начинающуюся с пикселя offset. Возвращает offset следующей страницы или -1.
int showPage(int offset) {
  oled.clear();
  oled.setRightMargin(4);
  oled.setLineSpacing(0);
  oled.setMarkdown(true);          // включить markdown
  oled.richBegin(64);              // страницы: строка, не поместившаяся целиком, уходит на следующую
  oled.setCursor(0, -offset);
  oled.printRich(TEXT);
  oled.setMarkdown(false);
  oled.setRightMargin(0);
  oled.setLineSpacing(1);
  int next = oled.richStopped() ? offset + oled.richStopY() : -1;
  oled.display();
  return next;
}

void setup() {
  Serial.begin(115200);
  if (!oled.begin(21, 22)) { Serial.println("OLED не найден"); while (true) delay(1000); }

  // Самый простой вариант без страниц: один вызов printMarkdown
  oled.clear();
  oled.setCursor(0, 0);
  oled.printMarkdown("**razeOLED** понимает *markdown*:\n- жирный\n- курсив\n- `код`");
  oled.display();
  delay(3000);
}

void loop() {
  int offset = 0;
  while (offset >= 0) {
    offset = showPage(offset);
    delay(3500);
  }
}
