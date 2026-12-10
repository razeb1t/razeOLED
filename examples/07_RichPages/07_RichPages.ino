// Пример 7: постраничное чтение длинного текста с формулами (как в читалке).
// Строка, которая не помещается на экран целиком, переходит на следующую страницу -
// внизу не остаётся обрезанных "огрызков".
#include <razeOLED.h>

razeOLED oled;

const char TEXT[] =
  "Шпаргалка по алгебре\n"
  "Корни квадратного уравнения: $x=\\frac{-b\\pm\\sqrt{b^2-4ac}}{2a}$\n"
  "Сумма арифметической прогрессии: $S_n=\\frac{n(a_1+a_n)}{2}$\n"
  "\n"
  "Логарифмы: $\\log_a(xy)=\\log_a x+\\log_a y$, $\\log_a x^k=k\\log_a x$\n"
  "Ряд: $\\sum_{k=1}^{n} k^2=\\frac{n(n+1)(2n+1)}{6}$\n"
  "Интеграл: $\\int_0^1 x^2\\,dx=\\frac{1}{3}$\n"
  "Предел: $\\lim_{x\\to0}\\frac{\\sin x}{x}=1$\n"
  "Обычный текст тоже переносится по словам и помещается страницами, как в книге.";

// Показывает страницу, начинающуюся с пикселя offset от начала текста.
// Возвращает offset следующей страницы или -1, если это последняя.
int showPage(int offset) {
  oled.clear();
  oled.setRightMargin(4);          // справа оставляем место
  oled.setLineSpacing(0);          // строки вплотную
  oled.richBegin(64);              // включить постраничный режим: нижняя граница = 64 px
  oled.setCursor(0, -offset);      // текст рисуется "выше экрана", видна нужная часть
  oled.printRich(TEXT);
  oled.setRightMargin(0);
  oled.setLineSpacing(1);
  int next = oled.richStopped() ? offset + oled.richStopY() : -1;   // где начнётся следующая страница
  oled.display();
  return next;
}

void setup() {
  Serial.begin(115200);
  if (!oled.begin(21, 22)) { Serial.println("OLED не найден"); while (true) delay(1000); }
}

void loop() {
  int offset = 0;
  while (offset >= 0) {
    offset = showPage(offset);
    delay(3500);                   // здесь вместо задержки можно ждать нажатие кнопки
  }
}
