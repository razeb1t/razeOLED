// Пример 4: картинки. Формат как в Adafruit_GFX: по строкам, старший бит слева.
// Свои картинки преобразуй скриптом tools/img2oled.py (python tools/img2oled.py картинка.png --width 32).
#include <razeOLED.h>

razeOLED oled;

// Сердечко 16x16
const uint8_t HEART[] PROGMEM = {
  0x00, 0x00, 0x0C, 0x30, 0x1E, 0x78, 0x3F, 0xFC, 0x7F, 0xFE, 0x7F, 0xFE, 0x7F, 0xFE, 0x7F, 0xFE,
  0x3F, 0xFC, 0x1F, 0xF8, 0x0F, 0xF0, 0x07, 0xE0, 0x03, 0xC0, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00};

void setup() {
  Serial.begin(115200);
  if (!oled.begin(21, 22)) { Serial.println("OLED не найден"); while (true) delay(1000); }
}

void loop() {
  for (int step = 0; step < 24; step++) {
    oled.clear();
    oled.setCursor(0, 0);
    oled.print("Картинки");

    // белое сердечко на прозрачном фоне
    oled.drawBitmap(8, 16, HEART, 16, 16);
    // чёрное сердечко на белой плашке: цвет 0 (чёрный), фон 1 (белый)
    oled.drawBitmap(40, 16, HEART, 16, 16, BLACK, WHITE);
    // "пульсирующее" сердечко
    if (step % 2 == 0) oled.drawBitmap(72, 16, HEART, 16, 16);
    else oled.drawBitmap(72, 16, HEART, 16, 16, WHITE, BLACK);

    oled.setCursor(0, 44);
    oled.print("drawBitmap(x,y,..)");
    oled.display();
    delay(250);
  }
  // Полноэкранную анимацию из кадров можно проиграть так (кадры - массивы 128x64):
  //   const uint8_t* const FRAMES[] = {frame1, frame2, frame3};
  //   oled.playFrames(FRAMES, 3, 10, true);   // 10 кадров/с, по кругу
}
