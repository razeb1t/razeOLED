# razeOLED

Мощная библиотека для OLED-дисплеев **SSD1306** и **SH1106** (I2C) на **ESP32** с упором на русский язык и математику.

- Русский и английский шрифт 5x7 (вся кириллица, включая Ё/ё), цифры, греческие буквы, математические символы, стрелки, валюты
- Обычный `print` / `println` / `printf` как в Serial (текст в UTF-8)
- **Формулы в стиле LaTeX**: дроби, корни, степени, индексы, суммы, интегралы, пределы, логарифмы, химические формулы
- Текст с формулами внутри `$...$`, автоматический перенос по словам и длинных формул
- **Постраничный вывод**: строки не обрезаются снизу, удобно для читалок и шпаргалок
- Графика: линии, прямоугольники, окружности, треугольники, индикатор прогресса
- Картинки, анимация, **видео из файла** (LittleFS / SPIFFS / SD)
- Бегущая строка, прокрутка, режимы переполнения
- Яркость в широком диапазоне, инверсия, поворот на 180°, выключение экрана

## Установка

### PlatformIO

В `platformio.ini` вашего проекта:

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
lib_deps =
    razebit/razeOLED@^1.0.0
```

> Замените `raze` на имя владельца пакета в реестре PlatformIO (ваше имя пользователя PlatformIO).
> Если в реестре нет других библиотек с таким же именем, можно писать просто `razeOLED`.

Либо установка прямо из репозитория GitHub:

```ini
lib_deps = https://github.com/razeb1t/razeOLED.git
```

### Arduino IDE

Скачайте репозиторий как ZIP и выберите **Скетч - Подключить библиотеку - Добавить .ZIP библиотеку**.

## Подключение

| Экран | ESP32 |
|-------|-------|
| VCC   | 3.3 V |
| GND   | GND   |
| SDA   | GPIO 21 (по умолчанию в Arduino-ESP32) |
| SCL   | GPIO 22 (по умолчанию в Arduino-ESP32) |

Любые другие пины задаются в `begin()`. Адрес экрана чаще всего `0x3C`, иногда `0x3D`.

## Быстрый старт

```cpp
#include <razeOLED.h>

razeOLED oled;

void setup() {
  if (!oled.begin(21, 22, 0x3C)) {      // SDA, SCL, адрес
    while (true) delay(1000);           // экран не найден
  }
  oled.println("Привет, мир!");
  oled.printf("Версия: %s\n", RAZEOLED_VERSION);
  oled.display();                       // вывести буфер на экран
}

void loop() {}
```

Все рисующие функции меняют только **буфер в памяти**. Чтобы изменения появились на экране, вызовите `display()`.

Для экранов 1.3" на SH1106 перед `begin()` добавьте `oled.setSH1106(true);`.

## Формулы

Формулы пишутся в синтаксисе LaTeX. В C++ строках обратный слэш нужно удваивать (`\\frac`).

```cpp
oled.printMathCentered("x=\\frac{-b\\pm\\sqrt{b^2-4ac}}{2a}");

// Текст с формулами внутри $...$
oled.setCursor(0, 0);
oled.printRich("Корни: $x=\\frac{-b\\pm\\sqrt{D}}{2a}$ где $D=b^2-4ac$");
oled.display();
```

Поддерживаются:

| Что | Как писать |
|-----|-----------|
| Дроби | `\frac{a}{b}`, `\dfrac{a}{b}`, простые `½ ⅓ ¼` |
| Корни | `\sqrt{x}`, `\sqrt[3]{x}` |
| Степени и индексы | `x^2`, `x^{n+1}`, `x_i`, `a_{12}`, `x_i^2`, также `² ³ ₁ ₂` |
| Суммы, произведения, интегралы | `\sum_{i=1}^{n}`, `\prod`, `\int_a^b` |
| Пределы | `\lim_{x\to0}` |
| Функции | `\log`, `\ln`, `\lg`, `\sin`, `\cos`, `\tan`, `\tg`, `\ctg`, `\arcsin`, `\exp`, `\max`, `\min`, `\det`, `\gcd` ... |
| Черта, вектор | `\overline{AB}`, `\vec{a}`, `\underline{x}` |
| Скобки по высоте формулы | `\left( ... \right)` |
| Текст в формуле | `\text{CaO}`, `\text{H}_2\text{O}` |
| Греческие буквы | `\alpha \beta \gamma \delta \pi \theta \lambda \mu \sigma \omega`, заглавные `\Delta \Sigma \Omega` и др. |
| Символы | `\pm \times \div \cdot \neq \leq \geq \approx \equiv \to \Rightarrow \infty \in \cup \cap \subset \forall \exists \angle \partial \nabla` и др. |
| Пробелы | `\,` `\;` `\quad` |

Команда, которой библиотека не знает, выводится как обычный текст.

**Перенос длинных формул.** Если формула шире экрана, она переносится после знака (`=`, `≈`, `+`, `-`, `±`, `×`, `·`, `→`, `≤` ...) на верхнем уровне скобок.
Дроби, корни, степени и `\left...\right` не разрываются. Знак остаётся в конце строки.

## Постраничный вывод

`printRich` умеет выводить текст с формулами так, чтобы строка, не поместившаяся целиком, переходила на следующую страницу
и внизу не оставалось обрезанных пикселей. Подробный рабочий пример: `examples/07_RichPages`.

```cpp
oled.clear();
oled.setRightMargin(4);          // место под полосу прокрутки
oled.setLineSpacing(0);          // строки вплотную
oled.richBegin(64);              // нижняя граница страницы = 64 px
oled.setCursor(0, -offset);      // offset - сколько пикселей текста уже пролистано
oled.printRich(TEXT);
int next = oled.richStopped() ? offset + oled.richStopY() : -1;   // где начнётся следующая страница
oled.display();
```

## Справочник

### Инициализация и экран

| Функция | Что делает |
|---------|-----------|
| `bool begin(sda=-1, scl=-1, addr=0x3C, w=128, h=64, clk=400000, wire=&Wire)` | запуск, `false` если экран не отвечает |
| `setSH1106(bool)` | режим SH1106 (вызывать **до** `begin`) |
| `display()` | вывести буфер на экран |
| `clear()` / `home()` | очистить буфер / курсор в начало |
| `setBrightness(0..255)` | яркость в широком диапазоне |
| `setContrast(0..255)` | только контраст (на некоторых модулях почти незаметен) |
| `invert(bool)` | инверсия цветов экрана |
| `flip(bool)` | поворот на 180° |
| `power(bool)` | включить / выключить экран |
| `setClock(hz)` | скорость I2C (для видео можно 800000-1000000) |
| `buffer()`, `width()`, `height()` | прямой доступ к буферу и размерам |

### Графика

`drawPixel`, `drawLine`, `drawFastHLine`, `drawFastVLine`, `drawRect`, `fillRect`, `invertRect`, `drawCircle`, `fillCircle`, `drawTriangle`,
`progressBar(x, y, w, h, процент)`. Цвета: `WHITE`, `BLACK`, `INVERSE`.

### Картинки и видео

| Функция | Что делает |
|---------|-----------|
| `drawBitmap(x, y, bmp, w, h, color=WHITE, bg=-1)` | картинка (формат Adafruit: по строкам, старший бит слева) |
| `playFrames(frames, n, fps, loop)` | анимация из массива указателей на кадры |
| `playFlat(data, n, fps, loop)` | анимация из одного массива кадров подряд |
| `playFile(LittleFS, "/video.bin", fps, loop)` | видео из файла |
| `onAbort(функция)` | функция, которая вернёт `true` для остановки видео или бегущей строки |

Конвертеры в папке `tools/`:

```bash
pip install pillow
python tools/img2oled.py logo.png --width 64            # картинка -> logo.h с массивом
python tools/video2oled.py clip.gif data/video.bin      # GIF -> файл кадров
python tools/video2oled.py clip.mp4 data/video.bin --fps 15   # видео (нужен ffmpeg)
```

### Текст

| Функция | Что делает |
|---------|-----------|
| `print`, `println`, `printf` | вывод как в Serial (UTF-8, перенос по краю экрана) |
| `setCursor(x, y)`, `getCursorX/Y()` | курсор в пикселях |
| `setTextSize(n)` | размер шрифта (1, 2, 3 ...) |
| `setTextColor(fg, bg=TRANSPARENT)` | цвет текста и фона (`BLACK, WHITE` = инвертированный текст) |
| `setBold`, `setUnderline`, `setStrike` | стили |
| `setMonospace(bool)` | `true` - 6 px на букву, `false` - пропорциональный шрифт (больше текста) |
| `setWrap(bool)` | перенос на следующую строку у края экрана |
| `setLineSpacing(px)`, `setRightMargin(px)` | отступы |
| `drawText(x, y, s)`, `textWidth(s)` | текст в точке / ширина |
| `printCentered(s, y)`, `printRight(s, y)` | выравнивание |
| `printWrapped(s)`, `lineCount(s)`, `viewText(s, topLine)` | перенос по словам и просмотр длинного текста |
| `scrollUp(px)`, `marquee(y, s, ms, loops)` | прокрутка, бегущая строка |
| `setOverflow(RO_CLIP / RO_SCROLL / RO_PAGE)` | что делать, когда текст дошёл до низа |

### Формулы

| Функция | Что делает |
|---------|-----------|
| `mathBox(f)` | размеры формулы без рисования (`ROBox`: ширина, высота над и под базовой линией) |
| `drawMath(x, y, f)` | формула в заданной точке |
| `printMath(f)` / `printMathCentered(f)` | формула с переносом в текущем месте / по центру |
| `printRich(s)` | текст с формулами в `$...$`, перенос, постраничный режим |
| `measureRich(s)` | высота текста с формулами без рисования |
| `richBegin`, `richStopped`, `richStopY` | постраничный режим `printRich` |

## Примеры

| Папка | Что показывает |
|-------|---------------|
| `01_Hello` | вывод текста, русский язык, числа |
| `02_Graphics` | фигуры, индикатор прогресса, анимация шарика |
| `03_Formulas` | формулы LaTeX, перенос длинных формул |
| `04_Bitmap` | картинки и их цвета |
| `05_Text` | стили, выравнивание, перенос, бегущая строка, прокрутка |
| `06_Brightness` | яркость, инверсия, поворот, выключение |
| `07_RichPages` | постраничное чтение текста с формулами |
| `08_VideoFile` | видео из файла на LittleFS |

В PlatformIO примеры можно взять из реестра (вкладка «Examples») или скопировать из папки `examples/`.

## Совместимость

Разработана для ESP32 (Arduino-ESP32). Платформа в манифесте: `espressif32`. Функция `playFile` доступна, если на плате есть `FS.h` (на ESP32 есть).

## Лицензия

MIT, см. файл `LICENSE`.
