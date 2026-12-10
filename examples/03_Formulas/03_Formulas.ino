// Пример 3: формулы в стиле LaTeX - дроби, корни, степени, суммы, интегралы, химия.
// Формула пишется обычной строкой. В C++ обратный слэш надо удваивать: \\frac вместо \frac.
#include <razeOLED.h>

razeOLED oled;

// Формулы, которые будем показывать по очереди
const char* FORMULAS[] = {
  "x=\\frac{-b\\pm\\sqrt{b^2-4ac}}{2a}",
  "S=\\sum_{i=1}^{n} i=\\frac{n(n+1)}{2}",
  "\\int_0^1 x^2\\,dx=\\frac{1}{3}",
  "\\lim_{x\\to0}\\frac{\\sin x}{x}=1",
  "\\log_a(xy)=\\log_a x+\\log_a y",
  "\\text{CaO}+\\text{H}_2\\text{O}=\\text{Ca(OH)}_2",
  // Длинная формула сама перенесётся на следующую строку (после =, +, -, ≈ ...)
  "E=mc^2=m\\cdot c\\cdot c\\approx 9\\cdot 10^{16}+1{,}5\\cdot 10^{16}-2\\cdot 10^{15}+7\\cdot 10^{14}",
};
const int N = sizeof(FORMULAS) / sizeof(FORMULAS[0]);

void setup() {
  Serial.begin(115200);
  if (!oled.begin(21, 22)) { Serial.println("OLED не найден"); while (true) delay(1000); }

  // 1) Текст с формулами внутри $...$ - всё переносится само
  oled.clear();
  oled.setCursor(0, 0);
  oled.printRich("Корни: $x=\\frac{-b\\pm\\sqrt{D}}{2a}$ где $D=b^2-4ac$");
  oled.display();
  delay(3000);
}

void loop() {
  for (int i = 0; i < N; i++) {
    oled.clear();

    // 2) printMathCentered - формула по центру экрана (по ширине), длинные переносятся
    ROBox bx = oled.mathBox(FORMULAS[i]);                 // размеры формулы без рисования
    oled.setCursor(0, bx.asc + bx.desc <= 64 ? (64 - (bx.asc + bx.desc)) / 2 : 0);
    oled.printMathCentered(FORMULAS[i]);

    oled.display();
    delay(2500);
  }
}
