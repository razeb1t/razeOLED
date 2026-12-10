// Пример 6: яркость, инверсия, поворот экрана, выключение.
#include <razeOLED.h>

razeOLED oled;

void draw(const char* title) {
  oled.clear();
  oled.setCursor(0, 0);
  oled.println(title);
  oled.drawRect(0, 20, 128, 44);
  oled.fillRect(8, 28, 50, 28);
  oled.display();
}

void setup() {
  Serial.begin(115200);
  if (!oled.begin(21, 22)) { Serial.println("OLED не найден"); while (true) delay(1000); }
}

void loop() {
  // setBrightness(0..255) - широкий диапазон (меняет контраст и питание пикселей).
  // setContrast(0..255) - только контраст: на некоторых модулях разница почти не видна.
  draw("Яркость: плавно");
  for (int v = 255; v >= 5; v -= 5) { oled.setBrightness(v); delay(15); }
  for (int v = 5; v <= 255; v += 5) { oled.setBrightness(v); delay(15); }

  draw("Инверсия");
  oled.invert(true);  delay(1200);
  oled.invert(false); delay(600);

  draw("Поворот на 180");
  oled.flip(true);    delay(1500);
  oled.flip(false);

  draw("Экран выключится");
  delay(1200);
  oled.power(false);  delay(1500);   // экран гаснет, содержимое памяти сохраняется
  oled.power(true);   delay(800);
}
