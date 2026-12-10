#include <Arduino.h>
#include <razeOLED.h>

razeOLED oled;
int16_t scrollY = 0;

static const char* kLongText =
  "Разбор формулы:\n"
  "Сумма ряда: $\\sum_{i=1}^{n} i = \\frac{n(n+1)}{2}$.\n"
  "Интеграл: $\\int_0^1 x^2\\,dx = \\frac{1}{3}$.\n"
  "Длинный текст с кириллицей, переносами и формулами без обрезки.";

void setup() {
  oled.begin();
}

void loop() {
  oled.clear();
  oled.setCursor(0, -scrollY);
  oled.richBegin(oled.height());
  oled.printRich(kLongText);
  oled.display();

  delay(1500);
  if (oled.richStopped()) {
    scrollY += 16;
  } else {
    scrollY = 0;
  }
}
