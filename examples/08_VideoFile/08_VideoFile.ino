// Пример 8: видео из файла на флеш-памяти (LittleFS).
// 1) Преобразуй видео:   python tools/video2oled.py клип.mp4 data/video.bin --fps 15
// 2) Положи data/video.bin рядом с platformio.ini и залей: pio run -t uploadfs
//    (в platformio.ini: board_build.filesystem = littlefs)
#include <razeOLED.h>
#include <LittleFS.h>

razeOLED oled;

// Остановка воспроизведения по кнопке: функция должна вернуть true
bool stopPressed() { return digitalRead(0) == LOW; }   // кнопка BOOT на плате ESP32

void setup() {
  Serial.begin(115200);
  pinMode(0, INPUT_PULLUP);
  if (!oled.begin(21, 22, 0x3C, 128, 64, 800000)) { Serial.println("OLED не найден"); while (true) delay(1000); }
  if (!LittleFS.begin(true)) { Serial.println("LittleFS не запустилась"); while (true) delay(1000); }
  oled.onAbort(stopPressed);
}

void loop() {
  // playFile(файловая система, путь, кадров в секунду, повторять по кругу)
  if (!oled.playFile(LittleFS, "/video.bin", 15, true)) {
    oled.clear();
    oled.setCursor(0, 0);
    oled.println("Нет файла video.bin");
    oled.println("См. пример 08");
    oled.display();
    delay(2000);
  }
}
