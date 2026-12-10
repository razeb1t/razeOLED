// Пример 1: "Привет, мир" - самый простой вывод текста.
// Подключение: SDA -> GPIO21, SCL -> GPIO22, VCC -> 3.3V, GND -> GND (пины можно поменять ниже).
#include <razeOLED.h>

razeOLED oled;

void setup() {
  Serial.begin(115200);

  // begin(SDA, SCL, адрес). Адрес чаще всего 0x3C, иногда 0x3D.
  if (!oled.begin(21, 22, 0x3C)) {
    Serial.println("OLED не найден: проверь провода и адрес (0x3C / 0x3D)");
    while (true) delay(1000);
  }
  // Для экрана 1.3" на SH1106 перед begin() добавь: oled.setSH1106(true);

  oled.setCursor(0, 0);
  oled.println("Привет, мир!");            // русский текст работает сразу (UTF-8)
  oled.println("Hello, world!");
  oled.print("Число пи = ");
  oled.println(3.14159, 3);                // как обычный Serial.print: 3 знака после точки
  oled.printf("Версия: %s\n", RAZEOLED_VERSION);

  oled.setTextSize(2);                     // крупный текст (x2)
  oled.println("Русский");
  oled.display();                          // ВАЖНО: пока не вызвать display(), на экране ничего не появится
}

void loop() {}
