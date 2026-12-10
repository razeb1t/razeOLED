#include <Arduino.h>
#include <razeOLED.h>

razeOLED oled;

void setup() {
  Serial.begin(115200);

  // Для SH1106 (1.3") раскомментируй строку ниже до begin():
  // oled.setSH1106(true);

  if (!oled.begin(21, 22, 0x3C, 128, 64, 400000)) {
    Serial.println("OLED not found");
    while (true) delay(100);
  }

  oled.clear();
  oled.setTextSize(1);
  oled.printRich("Привет, $ESP32$! Градус: $25^\\circ\\text{C}$, $\\pi \\approx 3.14$");
  oled.printMathCentered("\\frac{-b \\pm \\sqrt{D}}{2a}");
  oled.display();
}

void loop() {
}
