# razeOLED  — [Русский](./README_EN.md)

 Мощная и универсальная библиотека для работы с OLED-дисплеями на контроллерах **SSD1306** и **SH1106**

Библиотека наследует класс `Print` (`oled.print()`, `oled.println()`, `oled.printf()`), поддерживает UTF-8 с кириллицей (включая `Ё/ё`), греческими буквами, валютами, стрелками и математическими символами, умеет рендерить формулы в формате **мини-LaTeX** с переносом строк, выводить постраничный текст для читалок, рисовать примитивы и проигрывать анимации/видео из памяти и файловой системы (`LittleFS` / `SPIFFS` / `SD`). Отличная вещь для отображения математических, физических и химических формул

---

## Содержание

1. [Установка](#установка)
2. [Быстрый старт](#быстрый-старт)
3. [Инициализация и управление экраном](#инициализация-и-управление-экраном)
4. [Графические примитивы](#графические-примитивы)
5. [Картинки и воспроизведение видео](#картинки-и-воспроизведение-видео)
6. [Текст, шрифт и форматирование](#текст-шрифт-и-форматирование)
7. [Постраничный вывод и скроллинг читалки](#постраничный-вывод-и-скроллинг-читалки)
8. [Формулы (мини-LaTeX) и `printRich`](#формулы-мини-latex-и-printrich)
9. [Поддерживаемые символы, команды и функции](#поддерживаемые-символы-команды-и-функции)

---

## Установка

### Через PlatformIO Registry
Добавь в `platformio.ini`:

```ini
lib_deps =
    https://github.com/razeb1t/razeOLED.git
```
### Быстрый старт:
```cpp
#include <Arduino.h>
#include <razeOLED.h>

razeOLED oled;

void setup() {
  Serial.begin(9600);

  // Для дисплеев SH1106 (часто 1.3") вызови ДО begin():
  // oled.setSH1106(true);
  // по умолчанию SSD1306

  // begin(sda, scl, addr, width, height, freq)
  if (!oled.begin(21, 22, 0x3C, 128, 64, 400000)) {
    Serial.println("OLED не найден по I2C");
    while (true) delay(100);
  }

  oled.clear();
  oled.setTextSize(1);
  oled.printRich("Привет, $ESP32$! $x = \\frac{-b \\pm \\sqrt{D}}{2a}$");
  oled.display();
}

void loop() {}
```
### Инициализация и управление экраном
 * bool begin(int sda = -1, int scl = -1, uint8_t addr = 0x3C, uint8_t w = 128, uint8_t h = 64, uint32_t clk = 400000, TwoWire* wire = &Wire)
   Выделяет буфер кадра (w * h) / 8 байт, запускает I2C (wire->begin(sda, scl) при sda >= 0 && scl >= 0, иначе wire->begin()), задаёт частоту шины clk, проверяет отклик устройства по адресу addr, отправляет последовательность инициализации контроллера, очищает буфер и выводит пустой экран. Возвращает false, если не хватило памяти под буфер или экран не ответил на I2C.
 * void setSH1106(bool on)
   Переключает режим адресации под SH1106 (on = true, построчная запись с колонкой 0x02) или SSD1306 (on = false, горизонтальная адресация 0x20 / 0x00). Вызывать до begin().
 * void setClock(uint32_t hz)
   Меняет частоту шины I2C на лету (например, 800000 или 1000000 для более плавного видео).
 * void display()
   Отправляет содержимое внутреннего буфера кадра в дисплей. Пока не вызван display(), изменения рисуются только в ОЗУ.
 * void clear()
   Заполняет буфер нулями (0x00) и сбрасывает курсор в (0, 0).
 * void home()
   Сбрасывает курсор в (0, 0) без очистки буфера.
 * void setContrast(uint8_t v)
   Задаёт контрастность (0..255) командой 0x81.
 * void setBrightness(uint8_t v)
   Расширенная регулировка яркости (0..255): кроме контраста 0x81 подстраивает предзаряд (0xD9) и уровень VCOMH (0xDB), благодаря чему разница заметна даже на модулях, слабо реагирующих на один контраст.
 * void invert(bool on)
   Инвертирует цвета всего экрана (true — 0xA7, false — 0xA6).
 * void flip(bool on)
   Поворачивает изображение на 180° (0xA0/0xA1 и 0xC0/0xC8).
 * void power(bool on)
   Включает (0xAF) или гасит (0xAE) дисплей без потери буфера в ОЗУ.
 * uint8_t* buffer()
   Возвращает прямой указатель на буфер кадра (_w * _h / 8 байт).
 * int16_t width() const и int16_t height() const
   Возвращают ширину и высоту экрана в пикселях.
### Цвета рисования
***Доступны значения:***
 * BLACK (0) — погасить пиксель;
 * WHITE (1) — зажечь пиксель;
 * INVERSE (2) — инвертировать текущий пиксель (XOR);
 * TRANSPARENT (255) — прозрачный фон (используется для фона текста).
### Графические примитивы
***Все методы работают с координатами (x, y) и опциональным цветом c = WHITE:***
 * void drawPixel(int16_t x, int16_t y, uint8_t c = WHITE) — рисует точку с проверкой границ экрана.
 * void drawFastHLine(int16_t x, int16_t y, int16_t w, uint8_t c = WHITE) — горизонтальная линия.
 * void drawFastVLine(int16_t x, int16_t y, int16_t h, uint8_t c = WHITE) — вертикальная линия.
 * void drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t c = WHITE) — контур прямоугольника.
 * void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t c = WHITE) — закрашенный прямоугольник.
 * void invertRect(int16_t x, int16_t y, int16_t w, int16_t h) — инвертирует область w x h (INVERSE).
 * void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c = WHITE) — отрезок по алгоритму Брезенхэма.
 * void drawCircle(int16_t cx, int16_t cy, int16_t r, uint8_t c = WHITE) — контур окружности.
 * void fillCircle(int16_t cx, int16_t cy, int16_t r, uint8_t c = WHITE) — закрашенный круг.
 * void drawTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint8_t c = WHITE) — треугольник по трём вершинам.
 * void progressBar(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t percent) — рамка прогресс-бара и заполнение на 0..100%.
### Картинки и воспроизведение видео
***Формат битмапа соответствует стандарту Adafruit GFX: построчно, старший бит (0x80) — левый пиксель, ширина строки (w + 7) / 8 байт.***
 * void drawBitmap(int16_t x, int16_t y, const uint8_t* bmp, int16_t w, int16_t h, uint8_t color = WHITE, int16_t bg = -1)
   Рисует монохромный битмап. Если bg >= 0, нулевые биты тоже закрашиваются цветом bg; при bg < 0 фон остаётся прозрачным.
 * void onAbort(ROAbortFn f)
   Регистрирует коллбэк bool (*)(). Если функция вернёт true, воспроизведение видео (playFrames, playFlat, playFile) или бегущая строка (marquee) прервутся.
 * void playFrames(const uint8_t* const* frames, uint16_t n, uint16_t fps = 15, bool loop = false)
   Проигрывает массив из n указателей на полноэкранные кадры с заданным fps и опциональным зацикливанием loop.
 * void playFlat(const uint8_t* data, uint16_t n, uint16_t fps = 15, bool loop = false)
   Проигрывает n кадров, лежащих подряд в одном плоском массиве data (размер кадра ((w + 7) / 8) * h байт).
 * bool playFile(fs::FS& fs, const char* path, uint16_t fps = 15, bool loop = false)
   Читает и проигрывает сырой бинарный видеопоток из файла (LittleFS, SPIFFS, SD), где каждый кадр занимает ((w + 7) / 8) * h байт. Возвращает false, если файл не открылся или не хватило памяти под буфер кадра.
Пример воспроизведения из LittleFS:
```cpp
#include <LittleFS.h>
#include <razeOLED.h>

razeOLED oled;

bool stopRequested() {
  return digitalRead(0) == LOW; // прервать по кнопке BOOT
}

void setup() {
  oled.begin();
  LittleFS.begin(true);
  oled.setClock(800000);
  oled.onAbort(stopRequested);
  oled.playFile(LittleFS, "/anim.bin", 20, true);
}

void loop() {}
```
### Текст, шрифт и форматирование
***Позиция, размер и стиль***
 * void setCursor(int16_t x, int16_t y) / getCursorX() / getCursorY() — управление позицией текстового курсора.
 * void setTextSize(uint8_t s) — масштаб шрифта (s = 0 приводится к 1). Базовая высота символа — 8 * s пикселей.
 * void setTextColor(uint8_t fg, uint8_t bg = TRANSPARENT) — цвет символов и цвет фона ячейки.
 * void setLineSpacing(uint8_t px) — дополнительный межстрочный интервал в пикселях (по умолчанию 1). Итоговая высота строки: lineHeight() = 8 * _sz + _ls.
 * void setWrap(bool on) — автоперенос по достижении правого края при потоковом выводе через Print (oled.print(...)).
 * void setMonospace(bool on) — false (по умолчанию) включает пропорциональный шаг по непустым столбцам глифа (в строку помещается больше текста); true делает фиксированный шаг.
 * void setBold(bool on) — утолщение символов на s пикселей по горизонтали.
 * void setUnderline(bool on) — подчёркивание в нижней части строки.
 * void setStrike(bool on) — зачёркивание посередине символа.
 * void setOverflow(ROOverflow m, uint16_t pageDelayMs = 2000) — поведение при выходе курсора за нижний край экрана при выводе через Print:
   * RO_CLIP — обрезка/выход за пределы;
   * RO_SCROLL — автоматический сдвиг буфера вверх (scrollUp);
   * RO_PAGE — при переполнении вызывает display(), ждёт pageDelayMs мс, очищает экран и продолжает с (0, 0).
***Вывод и измерение текста***
 * size_t write(uint8_t c) / print(...) / println(...) / printf(...) — стандартный вывод через Print с декодированием UTF-8. \t выводится как 4 пробела.
 * int16_t drawText(int16_t x, int16_t y, const char* s) — рисует строку без переносов по словам (игнорирует \n) и возвращает её ширину в пикселях.
 * int16_t textWidth(const char* s) — возвращает ширину самой длинной строки в пикселях (учитывает \n).
 * void printCentered(const char* s, int16_t y) — центрирует строку по ширине экрана на координате y.
 * void printRight(const char* s, int16_t y) — выравнивает строку по правому краю экрана на координате y.
 * int16_t wrapText(const char* s, int16_t x0, int16_t y0, bool draw) — переносит текст по словам и по \n, при необходимости режет слова длиннее экрана по символам. Если draw == false, только считает количество строк. Обновляет _cx и _cy при draw == true.
 * void printWrapped(const char* s) — вызывает wrapText(s, _cx, _cy, true).
 * int16_t lineCount(const char* s) — возвращает число строк после переноса.
 * void scrollUp(int16_t px) — сдвигает буфер кадра вверх на px пикселей.
 * void marquee(int16_t y, const char* s, uint16_t ms = 15, uint8_t loops = 1) — блокирующая бегущая строка справа налево.
### Постраничный вывод и скроллинг читалки
***Для читалок, меню и длинных ответов ИИ предусмотрены инструменты постраничного расчёта и прокрутки:***
 * void viewText(const char* s, int16_t topLine)
   Очищает буфер и отрисовывает текст s с переносами так, чтобы сверху экрана начиналась строка с индексом topLine. Удобно привязывать к кнопкам «вверх/вниз» или энкодеру.
 * void setRightMargin(uint8_t px)
   Резервирует px пикселей справа (например, под полосу прокрутки) для printRich(), printMath() и printMathCentered().
 * void richBegin(int16_t bottom)
   Включает постраничный контроль перед вызовом printRich(s): задаёт нижнюю границу bottom (обычно oled.height()). Строка, не помещающаяся целиком до bottom, не рисуется (кроме случая y <= 0, чтобы не застрять на слишком высокой строке).
 * bool richStopped() const
   Возвращает true, если printRich() остановился из-за достижения нижней границы страницы.
 * int16_t richStopY() const
   Возвращает y-координату верха первой строки, которая не поместилась на страницу.
 * int16_t richEdgeTop() const и int16_t richEdgeH() const
   Возвращают верхнюю координату и полную высоту строки, пересекающей верхний край (y <= 0) при прокрутке отрицательным y курсора.
 * void setDry(bool d)
   Если d == true, printRich() выполняет расчёт геометрии без рисования в буфер.
 * int16_t measureRich(const char* s)
   Вычисляет итоговую высоту блока printRich(s) в пикселях (с учётом правого отступа и межстрочного интервала), сохраняя текущее состояние курсора и настроек страницы.
Пример вертикального скролла длинного текста с формулами:
```cpp
int16_t scrollY = 0;

void drawPage(const char* doc) {
  oled.clear();
  oled.setRightMargin(4);
  oled.setCursor(0, -scrollY);
  oled.richBegin(oled.height());
  oled.printRich(doc);

  // Простой индикатор прокрутки справа
  oled.drawFastVLine(oled.width() - 2, 0, oled.height(), WHITE);
  oled.display();
}
```
### Формулы (мини-LaTeX) и printRich
Библиотека умеет разбирать математические выражения и выводить смешанный текст, где формулы заключены в $ ... $ или даже без них!.
***Методы для формул***
 * ROBox mathBox(const char* f)
   Вычисляет метрики блока формулы f: w (ширина), asc (высота над базовой линией), desc (глубина под базовой линией).
 * ROBox drawMath(int16_t x, int16_t y, const char* f)
   Рисует формулу f, где y — верхняя граница блока формулы.
 * ROBox printMath(const char* f)
   Рисует формулу с текущей позиции курсора и автоматически переносит длинные выражения на следующую строку (после знаков отношений =, ≈, ≠, ≤, ≥, →, ⇒, бинарных операций +, -, ±, ×, ÷, ·, ∪, ∩ и \quad / пробелов, сначала на верхнем уровне скобок, а при необходимости и внутри скобок).
 * ROBox printMathCentered(const char* f)
   То же самое, но с центрированием каждой строки формулы по горизонтали.
 * void printRich(const char* s)
   Выводит строку с поддержкой переносов по словам, \n, длинных слов и встроенных формул в $...$. Автоматически выравнивает элементы одной строки по общей базовой линии с учётом высоты дробей, корней, сумм и индексов.
***Поддерживаемые конструкции мини-LaTeX***
 * Дроби: \frac{a}{b} и \dfrac{a}{b} (или \tfrac{a}{b} — алиас компактной дроби), а также готовые Unicode-дроби вроде ½, ⅓, ¼, ¾, ⅕ и т.д.
 * Корни: \sqrt{x} и корни произвольной степени \sqrt[3]{x}, \sqrt[n]{a+b}.
 * Степени и индексы: x^2, x^{n+1}, a_i, a_{12}, а также Unicode-надстрочники/подстрочники (², ³, ₀, ₁, ₙ, ᵢ и др.).
 * Операторы с пределами сверху/снизу: \sum_{i=1}^{n}, \prod_{k=1}^{m}, \lim_{x\to 0}, а также \int и \oint.
 * Надчёркивание, подчёркивание и векторы: \overline{AB} / \bar{x}, \underline{x}, \vec{a}.
 * Растягиваемые скобки: \left( ... \right), \left[ ... \right], \left\{ ... \right\} и вертикальные черты.
 * Оформление и текст внутри формул: \text{слова}, \mathrm{...}, \mathbf{...}, \mathit{...}, \mathbb{...}, \operatorname{...}.
 * Отступы в формулах: \, (узкий), \  (пробел), \; (средний), \quad (большой).
### Поддерживаемые символы, команды и функции
***Шрифты и таблицы (razeOLED_font.h)***
 * Основной шрифт 5x7: ASCII 0x20..0x7E.
 * Расширенная таблица RO_EXT: полная кириллица (Ё/ё, Б, Г, Д, Ж, З, И, Й, Л, П, У, Ф, Ц, Ч, Ш, Щ, Ъ, Ы, Ь, Э, Ю, Я и строчные), греческие буквы (Δ, Θ, Λ, Ψ, Ω, α, β, γ, δ, ε, θ, λ, μ, π, σ, ψ, ω), валюты и знаки (₽, €, £, ¥, ¢, §, №, °, ±, ×, ÷, ·, ¬, «, », ¡, ¿), типографика (—, ‘, ’, “, ”, „, •, …, ′, ″), стрелки (←, ↑, →, ↓, ↔, ⇐, ⇒, ⇔) и математические символы (∀, ∂, ∃, ∇, ∈, ∏, ∑, ∠, ∥, ∧, ∨, ∩, ∪, ∫, √, ∞, ∴, ∵, ≈, ≠, ≡, ≤, ≥, ⊂, ⊃, ⊆, ⊇, ⊥, ⌈, ⌉, ⌊, ⌋, ⟨, ⟩).
 * Алиасы RO_ALIAS: кириллические символы, совпадающие по начертанию с латиницей (А, В, Е, К, М, Н, О, Р, С, Т, Х, а, е, о, р, с, у, х, і), варианты греческих букв, множества чисел (mathbb-символы C, N, Q, R, Z), дефисы/тире и различные виды пробелов.
 * Мини-шрифт 3x5 (ro_mini): цифры 0..9, латиница A..Z / a..z и базовые знаки (+, -, =, (, ), ., ,, /, *, :, ', <, >, °, %, !, ?, |, _) для степеней, индексов и компактных дробей.
Именованные команды (\...)
Поддерживаются команды вида \alpha, \beta, \gamma, \delta, \epsilon, \varepsilon, \theta, \lambda, \mu, \nu, \pi, \rho, \sigma, \tau, \phi, \varphi, \chi, \psi, \omega, \Gamma, \Delta, \Theta, \Lambda, \Pi, \Sigma, \Phi, \Psi, \Omega, \infty, \pm, \times, \div, \cdot, \neq / \ne, \approx, \leq / \le, \geq / \ge, \equiv, \to / \rightarrow, \leftarrow, \leftrightarrow, \Rightarrow, \Leftarrow, \Leftrightarrow, \uparrow, \downarrow, \in, \notin, \cup, \cap, \subset, \supset, \subseteq, \supseteq, \forall, \exists, \nexists, \emptyset / \varnothing, \partial, \nabla, \angle, \perp, \parallel, \therefore, \because, \land / \wedge, \lor / \vee, \neg, \degree / \deg, \prime, \dots / \ldots / \cdots, \lfloor, \rfloor, \lceil, \rceil, \langle, \rangle, \ruble, \euro, \pounds.
Функции, печатаемые прямым текстом (RO_FN)
log, ln, lg, sin, cos, tan, tg, ctg, cot, arcsin, arccos, arctan, arctg, sh, ch, th, exp, max, min, det, sup, inf, mod, gcd, lcm, dim, sgn, Re, Im.
