// Пример 2: графика - линии, фигуры, индикатор прогресса, прыгающий шарик.
#include <razeOLED.h>

razeOLED oled;
int16_t bx = 20, by = 30, vx = 2, vy = 1;   // положение и скорость шарика
uint8_t progress = 0;

void setup() {
  Serial.begin(115200);
  if (!oled.begin(21, 22)) { Serial.println("OLED не найден"); while (true) delay(1000); }
}

void loop() {
  oled.clear();                              // очистить буфер (на экран попадёт после display())

  // рамка и фигуры
  oled.drawRect(0, 0, 128, 64);
  oled.drawLine(0, 0, 127, 63);
  oled.drawTriangle(100, 4, 124, 4, 112, 24);
  oled.fillRect(4, 4, 16, 10);
  oled.drawCircle(40, 16, 10);
  oled.fillCircle(70, 16, 6);

  // индикатор прогресса: x, y, ширина, высота, проценты
  oled.progressBar(4, 48, 100, 12, progress);
  oled.setCursor(108, 51);
  oled.print(progress);

  // прыгающий шарик
  bx += vx; by += vy;
  if (bx < 6 || bx > 121) vx = -vx;
  if (by < 26 || by > 44) vy = -vy;
  oled.fillCircle(bx, by, 3);

  // INVERSE инвертирует пиксели: белое станет чёрным и наоборот
  oled.invertRect(4, 36, 16, 8);

  oled.display();
  progress = (progress + 2) % 101;
  delay(30);
}
