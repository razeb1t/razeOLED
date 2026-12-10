// razeOLED — SSD1306 / SH1106 (I2C) для ESP32. Без зависимостей от Adafruit.
// Русский + English + цифры + математика + формулы (дроби, корни, степени, Σ, ∫, log) + картинки + видео.
// Документация: README.md, примеры: examples/
#pragma once
#include <Arduino.h>
#include <Wire.h>
#if defined(__has_include)
#if __has_include(<FS.h>)
#include <FS.h>
#define RAZEOLED_HAS_FS 1   // есть файловая система (LittleFS/SPIFFS/SD) -> доступен playFile()
#endif
#endif
#include <ctype.h>
#include <string.h>
#include "razeOLED_font.h"

#define RAZEOLED_VERSION "1.0.0"

// Цвета (если их уже определила другая библиотека - не переопределяем)
#ifndef BLACK
#define BLACK 0
#endif
#ifndef WHITE
#define WHITE 1
#endif
#ifndef INVERSE
#define INVERSE 2
#endif
#ifndef TRANSPARENT
#define TRANSPARENT 255
#endif

enum ROOverflow : uint8_t { RO_CLIP = 0, RO_SCROLL = 1, RO_PAGE = 2 };
struct ROBox { int16_t w, asc, desc; };   // размер блока формулы: ширина, высота над/под базовой линией
typedef bool (*ROAbortFn)();

class razeOLED : public Print {
 public:
  using Print::write;
  ~razeOLED() { if (_buf) free(_buf); }

  // ============ ИНИЦИАЛИЗАЦИЯ ============
  // sda/scl = -1 -> пины по умолчанию. Для SH1106 (1.3") вызови setSH1106(true) ДО begin().
  bool begin(int sda = -1, int scl = -1, uint8_t addr = 0x3C, uint8_t w = 128, uint8_t h = 64,
             uint32_t clk = 400000, TwoWire* wire = &Wire) {
    _wire = wire; _addr = addr; _w = w; _h = h; _size = (size_t)w * h / 8;
    if (_buf) free(_buf);
    _buf = (uint8_t*)calloc(_size, 1);
    if (!_buf) return false;
    if (sda >= 0 && scl >= 0) _wire->begin(sda, scl); else _wire->begin();
    _wire->setClock(clk);
    _wire->beginTransmission(_addr);
    if (_wire->endTransmission() != 0) return false;     // экран не отвечает
    const uint8_t seq[] = {0xAE, 0xD5, 0x80, 0xA8, (uint8_t)(h - 1), 0xD3, 0x00, 0x40, 0x8D, 0x14,
                           0xA1, 0xC8, 0xDA, (uint8_t)(h == 64 ? 0x12 : 0x02), 0x81, 0xCF, 0xD9, 0xF1,
                           0xDB, 0x40, 0xA4, 0xA6};
    for (size_t i = 0; i < sizeof(seq); i++) _cmd(seq[i]);
    if (!_sh1106) { _cmd(0x20); _cmd(0x00); }
    _cmd(0xAF);
    clear(); display();
    return true;
  }
  void setSH1106(bool on) { _sh1106 = on; }
  void setClock(uint32_t hz) { _wire->setClock(hz); }            // для видео можно 800000 / 1000000
  void display() {
    if (!_buf) return;
    uint8_t pages = _h / 8;
    if (_sh1106) {
      for (uint8_t p = 0; p < pages; p++) { _cmd(0xB0 + p); _cmd(0x02); _cmd(0x10); _data(_buf + (size_t)p * _w, _w); }
    } else {
      _cmd(0x21); _cmd(0); _cmd(_w - 1); _cmd(0x22); _cmd(0); _cmd(pages - 1);
      _data(_buf, _size);
    }
  }
  void clear() { memset(_buf, 0, _size); _cx = _cy = 0; }
  void home() { _cx = _cy = 0; }
  void setContrast(uint8_t v) {                                   // яркость 0..255 (команда и значение одним пакетом - так надёжнее на китайских клонах)
    _wire->beginTransmission(_addr); _wire->write((uint8_t)0x00); _wire->write((uint8_t)0x81); _wire->write(v); _wire->endTransmission();
  }
  // Яркость с большим диапазоном: кроме контраста меняет предзаряд (0xD9) и VCOMH (0xDB), поэтому разница видна и на модулях,
  // где один контраст почти ничего не меняет. v: 0..255.
  void setBrightness(uint8_t v) {
    const uint8_t pre = v >= 160 ? 0xF1 : v >= 64 ? 0x22 : 0x11;
    const uint8_t vcom = v >= 160 ? 0x40 : v >= 64 ? 0x20 : 0x00;
    _wire->beginTransmission(_addr);
    _wire->write((uint8_t)0x00); _wire->write((uint8_t)0x81); _wire->write(v);
    _wire->write((uint8_t)0xD9); _wire->write(pre); _wire->write((uint8_t)0xDB); _wire->write(vcom);
    _wire->endTransmission();
  }
  void invert(bool on) { _cmd(on ? 0xA7 : 0xA6); }
  void flip(bool on) { _cmd(on ? 0xA0 : 0xA1); _cmd(on ? 0xC0 : 0xC8); }   // поворот на 180°
  void power(bool on) { _cmd(on ? 0xAF : 0xAE); }
  uint8_t* buffer() { return _buf; }
  int16_t width() const { return _w; }
  int16_t height() const { return _h; }

  // ============ ГРАФИКА ============
  void drawPixel(int16_t x, int16_t y, uint8_t c = WHITE) {
    if ((uint16_t)x >= _w || (uint16_t)y >= _h) return;
    uint8_t* p = &_buf[x + (y >> 3) * _w]; uint8_t m = 1 << (y & 7);
    if (c == WHITE) *p |= m; else if (c == BLACK) *p &= ~m; else *p ^= m;
  }
  void drawFastHLine(int16_t x, int16_t y, int16_t w, uint8_t c = WHITE) { for (int16_t i = 0; i < w; i++) drawPixel(x + i, y, c); }
  void drawFastVLine(int16_t x, int16_t y, int16_t h, uint8_t c = WHITE) { for (int16_t i = 0; i < h; i++) drawPixel(x, y + i, c); }
  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t c = WHITE) {
    for (int16_t j = 0; j < h; j++) drawFastHLine(x, y + j, w, c);
  }
  void drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t c = WHITE) {
    drawFastHLine(x, y, w, c); drawFastHLine(x, y + h - 1, w, c);
    drawFastVLine(x, y, h, c); drawFastVLine(x + w - 1, y, h, c);
  }
  void invertRect(int16_t x, int16_t y, int16_t w, int16_t h) { fillRect(x, y, w, h, INVERSE); }
  void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c = WHITE) {
    int16_t dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, err = dx + dy;
    for (;;) {
      drawPixel(x0, y0, c);
      if (x0 == x1 && y0 == y1) break;
      int16_t e2 = 2 * err;
      if (e2 >= dy) { err += dy; x0 += sx; }
      if (e2 <= dx) { err += dx; y0 += sy; }
    }
  }
  void drawCircle(int16_t cx, int16_t cy, int16_t r, uint8_t c = WHITE) {
    int16_t x = r, y = 0, e = 1 - r;
    while (x >= y) {
      drawPixel(cx + x, cy + y, c); drawPixel(cx - x, cy + y, c); drawPixel(cx + x, cy - y, c); drawPixel(cx - x, cy - y, c);
      drawPixel(cx + y, cy + x, c); drawPixel(cx - y, cy + x, c); drawPixel(cx + y, cy - x, c); drawPixel(cx - y, cy - x, c);
      y++; if (e < 0) e += 2 * y + 1; else { x--; e += 2 * (y - x) + 1; }
    }
  }
  void fillCircle(int16_t cx, int16_t cy, int16_t r, uint8_t c = WHITE) {
    for (int16_t y = -r; y <= r; y++) {
      int16_t d = (int16_t)sqrtf((float)(r * r - y * y) + 0.5f);
      drawFastHLine(cx - d, cy + y, 2 * d + 1, c);
    }
  }
  void drawTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint8_t c = WHITE) {
    drawLine(x0, y0, x1, y1, c); drawLine(x1, y1, x2, y2, c); drawLine(x2, y2, x0, y0, c);
  }
  void progressBar(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t percent) {
    if (percent > 100) percent = 100;
    drawRect(x, y, w, h); fillRect(x + 2, y + 2, (int32_t)(w - 4) * percent / 100, h - 4);
  }

  // ============ КАРТИНКИ И ВИДЕО (формат Adafruit: по строкам, старший бит слева) ============
  void drawBitmap(int16_t x, int16_t y, const uint8_t* bmp, int16_t w, int16_t h, uint8_t color = WHITE, int16_t bg = -1) {
    int16_t bw = (w + 7) / 8;
    for (int16_t j = 0; j < h; j++)
      for (int16_t i = 0; i < w; i++) {
        if (pgm_read_byte(bmp + j * bw + (i >> 3)) & (0x80 >> (i & 7))) drawPixel(x + i, y + j, color);
        else if (bg >= 0) drawPixel(x + i, y + j, (uint8_t)bg);
      }
  }
  void onAbort(ROAbortFn f) { _abort = f; }   // функция, которая вернёт true -> остановить видео/бегущую строку
  // массив указателей на кадры (каждый кадр = bitmap на весь экран)
  void playFrames(const uint8_t* const* frames, uint16_t n, uint16_t fps = 15, bool loop = false) {
    uint32_t t0 = millis(), k = 0;
    do {
      for (uint16_t i = 0; i < n; i++) {
        memset(_buf, 0, _size); drawBitmap(0, 0, frames[i], _w, _h); display();
        if (_pace(t0, ++k, fps)) return;
      }
    } while (loop);
  }
  // один длинный массив: кадры подряд друг за другом
  void playFlat(const uint8_t* data, uint16_t n, uint16_t fps = 15, bool loop = false) {
    size_t fs_ = ((_w + 7) / 8) * (size_t)_h; uint32_t t0 = millis(), k = 0;
    do {
      for (uint16_t i = 0; i < n; i++) {
        memset(_buf, 0, _size); drawBitmap(0, 0, data + i * fs_, _w, _h); display();
        if (_pace(t0, ++k, fps)) return;
      }
    } while (loop);
  }
  // видео из файла (LittleFS / SPIFFS / SD): кадры подряд, каждый (w/8)*h байт. Конвертер: tools/video2oled.py
#ifdef RAZEOLED_HAS_FS
  bool playFile(fs::FS& fs, const char* path, uint16_t fps = 15, bool loop = false) {
    fs::File f = fs.open(path, "r"); if (!f) return false;
    size_t fsz = ((_w + 7) / 8) * (size_t)_h;
    uint8_t* fb = (uint8_t*)malloc(fsz); if (!fb) { f.close(); return false; }
    uint32_t t0 = millis(), k = 0;
    for (;;) {
      if (f.read(fb, fsz) != fsz) { if (loop) { f.seek(0); continue; } break; }
      memset(_buf, 0, _size); drawBitmap(0, 0, fb, _w, _h); display();
      if (_pace(t0, ++k, fps)) break;
    }
    free(fb); f.close(); return true;
  }
#endif

  // ============ ТЕКСТ ============
  void setCursor(int16_t x, int16_t y) { _cx = x; _cy = y; }
  int16_t getCursorX() const { return _cx; }
  int16_t getCursorY() const { return _cy; }
  void setTextSize(uint8_t s) { _sz = s ? s : 1; }
  void setTextColor(uint8_t fg, uint8_t bg = TRANSPARENT) { _fg = fg; _bg = bg; }
  void setLineSpacing(uint8_t px) { _ls = px; }          // доп. отступ между строками (по умолчанию 1)
  void setWrap(bool on) { _wrap = on; }
  // ---- Постраничный вывод printRich (читалки): строка, которая не влезает целиком, не рисуется.
  // richBegin(64) перед printRich; после него richStopped() = страница кончилась, richStopY() = верх первой не поместившейся строки.
  // Строка, начинающаяся на самом верху (y <= 0), рисуется всегда, чтобы страница не застряла на слишком высокой формуле.
  void richBegin(int16_t bottom) { _pgBottom = bottom; _stopped = false; _stopY = 0; _edgeTop = 0; _edgeH = 0; }
  void setDry(bool d) { _dry = d; }                  // printRich только считает размеры, ничего не рисуя
  bool richStopped() const { return _stopped; }
  int16_t richStopY() const { return _stopY; }
  int16_t richEdgeTop() const { return _edgeTop; }   // верх строки, пересекающей верхний край экрана (<= 0)
  int16_t richEdgeH() const { return _edgeH; }       // её высота вместе с межстрочным отступом
  // Высота текста при выводе printRich без рисования (учитывает правый отступ и межстрочный интервал).
  int16_t measureRich(const char* s) {
    const int16_t sx = _cx, sy = _cy, sb = _pgBottom, st = _stopY, et = _edgeTop, eh = _edgeH; const bool ss = _stopped, sd = _dry;
    _pgBottom = 0; _dry = true; _cx = 0; _cy = 0;
    printRich(s);
    const int16_t h = _cy;
    _cx = sx; _cy = sy; _pgBottom = sb; _stopY = st; _edgeTop = et; _edgeH = eh; _stopped = ss; _dry = sd;
    return h;
  }
  void setRightMargin(uint8_t px) { _rm = px; }          // отступ справа для printRich/printMath (например под полосу прокрутки)
  void setMonospace(bool on) { _mono = on; }             // false = пропорциональный (больше текста в строке)
  void setBold(bool on) { _bold = on; }
  void setUnderline(bool on) { _ul = on; }
  void setStrike(bool on) { _st = on; }
  void setOverflow(ROOverflow m, uint16_t pageDelayMs = 2000) { _ovf = m; _pageMs = pageDelayMs; }
  int16_t lineHeight() const { return 8 * _sz + _ls; }

  int16_t drawText(int16_t x, int16_t y, const char* s) {   // без переноса, возвращает ширину
    int16_t x0 = x;
    while (*s) { uint16_t c = _u8next(s); if (c == '\n') continue; x += _glyph(c, x, y, true); }
    return x - x0;
  }
  int16_t textWidth(const char* s) {
    int16_t best = 0, cur = 0;
    while (*s) { uint16_t c = _u8next(s); if (c == '\n') { if (cur > best) best = cur; cur = 0; } else cur += _glyph(c, 0, 0, false); }
    return cur > best ? cur : best;
  }
  void printCentered(const char* s, int16_t y) { drawText((_w - textWidth(s)) / 2, y, s); }
  void printRight(const char* s, int16_t y) { drawText(_w - textWidth(s), y, s); }

  // Перенос по словам. Возвращает число строк. draw=false — просто посчитать.
  int16_t wrapText(const char* s, int16_t x0, int16_t y0, bool draw) {
    int16_t x = x0, y = y0, lines = 1; bool wrapped = false;
    while (*s) {
      if (*s == '\n') { x = 0; y += lineHeight(); lines++; s++; wrapped = false; continue; }
      const char* e = s; bool sp = (*s == ' ');
      while (*e && *e != '\n' && ((*e == ' ') == sp)) e++;
      int16_t w = _width(s, e);
      if (sp && wrapped && x == 0) { s = e; continue; }
      if (!sp && x + w > _w && x > 0) { x = 0; y += lineHeight(); lines++; wrapped = true; }
      if (!sp && w > _w) {                                  // слово длиннее экрана — режем по символам
        const char* q = s;
        while (q < e) {
          const char* q0 = q; uint16_t c = _u8next(q); int16_t aw = _glyph(c, 0, 0, false);
          if (x + aw > _w && x > 0) { x = 0; y += lineHeight(); lines++; }
          if (draw) _glyph(c, x, y, true);
          x += aw; (void)q0;
        }
      } else { if (draw) { const char* q = s; int16_t xx = x; while (q < e) { uint16_t c = _u8next(q); xx += _glyph(c, xx, y, true); } } x += w; wrapped = false; }
      s = e;
    }
    if (draw) { _cx = x; _cy = y; }
    return lines;
  }
  void printWrapped(const char* s) { wrapText(s, _cx, _cy, true); }
  int16_t lineCount(const char* s) { return wrapText(s, 0, 0, false); }
  // Просмотр длинного текста: topLine = с какой строки показывать (листай кнопками)
  void viewText(const char* s, int16_t topLine) {
    memset(_buf, 0, _size); wrapText(s, 0, -(int16_t)topLine * lineHeight(), true); display();
  }
  void scrollUp(int16_t px) {
    if (px <= 0) return;
    if (px >= _h) { memset(_buf, 0, _size); return; }
    uint8_t pg = px / 8, bs = px % 8, pages = _h / 8;
    for (int16_t x = 0; x < _w; x++)
      for (uint8_t p = 0; p < pages; p++) {
        uint8_t lo = (p + pg < pages) ? _buf[x + (p + pg) * _w] : 0;
        uint8_t hi = (p + pg + 1 < pages) ? _buf[x + (p + pg + 1) * _w] : 0;
        _buf[x + p * _w] = bs ? (uint8_t)((lo >> bs) | (hi << (8 - bs))) : lo;
      }
  }
  void marquee(int16_t y, const char* s, uint16_t ms = 15, uint8_t loops = 1) {   // бегущая строка (блокирующая)
    int16_t tw = textWidth(s);
    for (uint8_t l = 0; l < loops; l++)
      for (int16_t x = _w; x > -tw; x--) {
        fillRect(0, y, _w, 8 * _sz, BLACK); drawText(x, y, s); display(); delay(ms);
        if (_abort && _abort()) return;
      }
  }

  // ============ ФОРМУЛЫ ============
  // Мини-LaTeX: \frac{a}{b}  \dfrac{a}{b}  \sqrt{x}  \sqrt[3]{x}  x^2  x^{n+1}  x_i  a_{12}  \log_2 x  \ln  \sin
  //   \sum_{i=1}^{n}  \prod  \int_a^b  \lim_{x\to0}  \overline{AB}  \vec{a}  \underline{x}  \left( ... \right)
  //   \alpha \beta \pi \infty \pm \neq \leq \geq \approx \to \Rightarrow \in \cup \cap \forall \exists \angle ...
  //   \text{слова}  \,  \;  \quad ;  простые дроби ½ ⅓ ¼ и ¹²³ ₀₁₂ в строке работают сами.
  ROBox mathBox(const char* f) { const char* p = f; return _mSeq(p, nullptr, false, 0, 0, _sz, false); }
  ROBox drawMath(int16_t x, int16_t y, const char* f) {      // y = верх блока
    ROBox bx = mathBox(f); const char* p = f;
    _mSeq(p, nullptr, true, x, y + bx.asc, _sz, false);
    return bx;
  }
  // Длинная формула сама переносится на следующую строку (после =, ≈, +, -, ±, ×, ·, →, ≤ ... на верхнем уровне скобок).
  ROBox printMath(const char* f) { return _printMathW(f, false); }
  ROBox printMathCentered(const char* f) { return _printMathW(f, true); }
  // Текст с формулами в $...$ :  printRich("Корни: $x=\\frac{-b\\pm\\sqrt{D}}{2a}$ где $D=b^2-4ac$");
  // Перенос: между словами, внутри длинных формул (после =, ≈, +, -, ... ) и длинных слов, плюс по \n.
  // Текст любой длины: разбирается окнами, поэтому ответ ИИ на несколько абзацев не обрезается.
  // Чтобы листать, поставь курсор выше экрана: setCursor(0, -смещение); всё, что вне экрана, обрезается.
  // После вызова getCursorY() = низ текста.
  void printRich(const char* s) {
    const int16_t W = _w - _rm;
    while (*s) {
      const char* le = s; while (*le && *le != '\n') le++;
      if (le == s) {
        if (_pgBottom > 0 && _cy > 0 && _cy + 8 * _sz > _pgBottom) { _stopped = true; _stopY = _cy; return; }
        if (_cy <= 0 && _cy + 8 * _sz > 0 && _edgeH == 0) { _edgeTop = _cy; _edgeH = 8 * _sz + _ls; }
        _cx = 0; _cy += 8 * _sz + _ls; _checkOverflow(); s++; continue;
      }

      struct Seg { const char* b; const char* e; bool math; int16_t w; int16_t asc; int16_t desc; };
      const int SEGMAX = 80, SEGLIM = SEGMAX - 26;
      Seg segs[SEGMAX];
      const char* q = s; bool inM = false;
      while (q < le) {
        int nSeg = 0;
        while (q < le && nSeg < SEGLIM) {                        // разобрать очередное окно сегментов
          const char* e = q; while (e < le && *e != '$') e++;
          if (!inM) {
            const char* p = q;
            while (p < e && nSeg < SEGLIM) {
              const char* wEnd = p; bool sp = (*p == ' ');
              while (wEnd < e && ((*wEnd == ' ') == sp)) wEnd++;
              int16_t ww = _width(p, wEnd);
              if (sp || ww <= W) { segs[nSeg++] = {p, wEnd, false, ww, (int16_t)(7 * _sz), (int16_t)_sz}; p = wEnd; continue; }
              const char* a = p;                                  // слово шире экрана: режем на куски по символам
              while (a < wEnd && nSeg < SEGLIM) {
                const char* bb = a; int16_t pw = 0;
                while (bb < wEnd) { const char* nb = bb; uint16_t c = _u8next(nb); int16_t aw = _glyph(c, 0, 0, false); if (pw + aw > W && bb > a) break; pw += aw; bb = nb; }
                segs[nSeg++] = {a, bb, false, pw, (int16_t)(7 * _sz), (int16_t)_sz}; a = bb;
              }
              p = a;
              if (a < wEnd) break;                                // окно полно - продолжим со следующего
            }
            q = p;
            if (p >= e) { q = (e < le) ? e + 1 : e; inM = true; } else break;
          } else {
            const char* ch[26]; int nc = _mSplit(q, e, ch);       // формула -> куски, между которыми можно переносить
            for (int k = 0; k < nc && nSeg < SEGMAX; k++) {
              const char* t = ch[k];
              ROBox bx = _mSeq(t, ch[k + 1], false, 0, 0, _sz, false);
              segs[nSeg++] = {ch[k], ch[k + 1], true, bx.w, bx.asc, bx.desc};
            }
            q = (e < le) ? e + 1 : e; inM = false;
          }
        }
        const bool more = q < le;                                 // за окном есть ещё текст строки

        int idx = 0;
        while (idx < nSeg) {
          int start = idx;
          int16_t lineW = 0, asc = 7 * _sz, desc = _sz;
          while (idx < nSeg) {
            const Seg& g = segs[idx];
            bool isSp = !g.math && *g.b == ' ';
            if (!isSp && lineW > 0 && lineW + g.w > W) break;     // не влезает -> на новую строку
            lineW += g.w;
            if (g.asc > asc) asc = g.asc;
            if (g.desc > desc) desc = g.desc;
            idx++;
          }
          if (more && idx >= nSeg && start > 0) {                 // последняя строка окна может продолжиться - разберём заново
            q = segs[start].b; inM = segs[start].math;
            break;
          }
          if (_pgBottom > 0 && _cy > 0 && _cy + asc + desc > _pgBottom) { _stopped = true; _stopY = _cy; return; }   // не влезает - страница кончилась
          if (_cy <= 0 && _cy + asc + desc > 0 && _edgeH == 0) { _edgeTop = _cy; _edgeH = asc + desc + _ls; }
          int16_t baseY = _cy + asc;
          int16_t x = _cx;
          for (int k = start; k < idx; k++) {
            if (!segs[k].math) {
              if (x == 0 && *segs[k].b == ' ') continue;
              const char* t = segs[k].b;
              while (t < segs[k].e) {
                uint16_t c = _u8next(t);
                int16_t aw = _glyph(c, 0, 0, false);
                if (_wrap && x > 0 && x + aw > W) break;
                _glyph(c, x, baseY - 7 * _sz, !_dry);
                x += aw;
              }
            } else {
              const char* t = segs[k].b;
              ROBox bx = _mSeq(t, segs[k].e, !_dry, x, baseY, _sz, false);
              x += bx.w;
            }
          }
          _cx = 0;
          _cy += asc + desc + _ls;
          _checkOverflow();
        }
      }
      s = *le ? le + 1 : le;
    }
  }

  // ============ Print: oled.print("Привет"), oled.println(3.14), oled.printf(...) ============
  size_t write(uint8_t c) override {
    if (c < 0x80) { _u8n = 0; _emit(c); return 1; }
    if ((c & 0xC0) == 0x80) {
      if (_u8n && --_u8n == 0) { _u8c = (_u8c << 6) | (c & 0x3F); _emit(_u8c > 0xFFFF ? 0xFFFD : (uint16_t)_u8c); }
      else if (_u8n) _u8c = (_u8c << 6) | (c & 0x3F);
      return 1;
    }
    if ((c & 0xE0) == 0xC0) { _u8c = c & 0x1F; _u8n = 1; }
    else if ((c & 0xF0) == 0xE0) { _u8c = c & 0x0F; _u8n = 2; }
    else if ((c & 0xF8) == 0xF0) { _u8c = c & 0x07; _u8n = 3; }
    else _u8n = 0;
    return 1;
  }

 private:
  TwoWire* _wire = &Wire; uint8_t _addr = 0x3C; int16_t _w = 128, _h = 64; size_t _size = 0; uint8_t* _buf = nullptr;
  bool _sh1106 = false;
  int16_t _cx = 0, _cy = 0; uint8_t _sz = 1, _fg = WHITE, _bg = TRANSPARENT, _ls = 1;
  bool _wrap = true, _mono = false, _bold = false, _ul = false, _st = false, _mLim = false; uint8_t _rm = 0;
  int16_t _pgBottom = 0, _stopY = 0, _edgeTop = 0, _edgeH = 0; bool _stopped = false, _dry = false;   // постраничный режим printRich
  ROOverflow _ovf = RO_CLIP; uint16_t _pageMs = 2000; ROAbortFn _abort = nullptr;
  uint32_t _u8c = 0; uint8_t _u8n = 0;

  void _cmd(uint8_t c) { _wire->beginTransmission(_addr); _wire->write((uint8_t)0x00); _wire->write(c); _wire->endTransmission(); }
  void _data(const uint8_t* d, size_t n) {
    while (n) { size_t k = n > 64 ? 64 : n; _wire->beginTransmission(_addr); _wire->write((uint8_t)0x40); _wire->write(d, k); _wire->endTransmission(); d += k; n -= k; }
  }
  bool _pace(uint32_t t0, uint32_t k, uint16_t fps) {
    uint32_t due = t0 + k * 1000UL / (fps ? fps : 1);
    while ((int32_t)(millis() - due) < 0) delay(1);
    return _abort && _abort();
  }
#ifdef _max
#undef _max
#endif
  static int16_t _roMax(int16_t a, int16_t b) { return a > b ? a : b; }
  static ROBox _box(int16_t w, int16_t a, int16_t d) { ROBox r; r.w = w; r.asc = a; r.desc = d; return r; }

  static uint16_t _u8next(const char*& p) {
    uint8_t c = (uint8_t)*p++;
    if (c < 0x80) return c;
    int n = (c & 0xE0) == 0xC0 ? 1 : (c & 0xF0) == 0xE0 ? 2 : (c & 0xF8) == 0xF0 ? 3 : 0;
    uint32_t cp = n == 1 ? (c & 0x1F) : n == 2 ? (c & 0x0F) : (c & 0x07);
    while (n-- > 0 && ((uint8_t)*p & 0xC0) == 0x80) cp = (cp << 6) | ((uint8_t)*p++ & 0x3F);
    return cp > 0xFFFF ? 0xFFFD : (uint16_t)cp;
  }
  int16_t _width(const char* s, const char* e) { int16_t w = 0; while (s < e) { uint16_t c = _u8next(s); w += _glyph(c, 0, 0, false); } return w; }

  void _px(int16_t x, int16_t y, uint8_t s) { if (s == 1) drawPixel(x, y, _fg); else fillRect(x, y, s, s, _fg); }
  void _mini(uint16_t g, int16_t x, int16_t y, uint8_t s) {
    if (g == 0xFFFF) return;
    for (uint8_t r = 0; r < 5; r++) for (uint8_t c = 0; c < 3; c++)
      if ((g >> (12 - 3 * r)) & (4 >> c)) _px(x + c * s, y + r * s, s);
  }
  int16_t _miniStr(const char* t, int16_t x, int16_t y, uint8_t s, bool draw) {
    int16_t w = 0;
    for (; *t; t++) { if (draw) _mini(ro_mini(*t), x + w, y, s); w += 4 * s; }
    return w - s;
  }
  int16_t _vulgar(uint8_t n, uint8_t d, int16_t x, int16_t y, uint8_t s, bool draw) {
    char nb[4], db[4]; snprintf(nb, sizeof nb, "%u", n); snprintf(db, sizeof db, "%u", d);
    int16_t nw = _miniStr(nb, 0, 0, s, false), dw = _miniStr(db, 0, 0, s, false);
    if (draw) {
      _miniStr(nb, x, y, s, true);
      drawLine(x + nw + s, y + 6 * s, x + nw + 2 * s, y + s, _fg);
      _miniStr(db, x + nw + 3 * s, y + 3 * s, s, true);
    }
    return nw + 3 * s + dw + s;
  }

  // Рисует (или меряет) один символ, левый верх ячейки (x,y). Возвращает шаг в пикселях.
  int16_t _glyph(uint16_t cp, int16_t x, int16_t y, bool draw) {
    uint8_t s = _sz, kind; uint16_t mc; uint8_t vn, vd;
    if (ro_script(cp, kind, mc)) {
      if (draw) _mini(ro_mini(mc), x, y + (kind == 2 ? 3 * s : 0), s);
      return 4 * s + (_bold ? s : 0);
    }
    if (ro_vulgar(cp, vn, vd)) return _vulgar(vn, vd, x, y, s, draw);
    uint16_t over = 0;
    if (cp == 0x2209) { cp = 0x2208; over = '/'; } else if (cp == 0x2204) { cp = 0x2203; over = '/'; } else if (cp == 0x2205) { cp = 'O'; over = '/'; }
    const uint8_t* col; uint8_t w;
    if (!ro_find(cp, col, w) && !ro_find('?', col, w)) return 6 * s;
    uint8_t lo = 0, hi = w; int16_t adv, off;
    if (_mono) { adv = (w > 5 ? w : 5) + 1; off = w < 5 ? (5 - w) / 2 : 0; }
    else {
      while (lo < w && !col[lo]) lo++;
      while (hi > lo && !col[hi - 1]) hi--;
      adv = (lo == hi) ? 3 : (hi - lo) + 1; off = -(int16_t)lo;
    }
    int16_t advpx = adv * s + (_bold ? s : 0);
    if (!draw) return advpx;
    if (_bg != TRANSPARENT) fillRect(x, y, advpx, 8 * s, _bg);
    for (uint8_t c = lo; c < hi; c++)
      for (uint8_t r = 0; r < 8; r++)
        if (col[c] & (1 << r)) {
          int16_t px = x + (off + c) * s, py = y + r * s;
          _px(px, py, s); if (_bold) _px(px + s, py, s);
        }
    if (over) { uint8_t sb = _bg; _bg = TRANSPARENT; _glyph(over, x, y, true); _bg = sb; }
    if (_ul) fillRect(x, y + 7 * s, advpx, s, _fg);
    if (_st) fillRect(x, y + 3 * s, advpx, s, _fg);
    return advpx;
  }

  void _newline() { _cx = 0; _cy += lineHeight(); _checkOverflow(); }
  void _checkOverflow() {
    if (_cy + 8 * _sz <= _h) return;
    if (_ovf == RO_SCROLL) { int16_t d = _cy + 8 * _sz - _h; scrollUp(d); _cy -= d; }
    else if (_ovf == RO_PAGE) { display(); delay(_pageMs); memset(_buf, 0, _size); _cx = _cy = 0; }
  }
  void _emit(uint16_t cp) {
    if (cp == '\n') { _newline(); return; }
    if (cp == '\r') return;
    if (cp == '\t') { for (int i = 0; i < 4; i++) _emit(' '); return; }
    int16_t adv = _glyph(cp, 0, 0, false);
    if (_wrap && _cx > 0 && _cx + adv > _w) _newline();
    _glyph(cp, _cx, _cy, true); _cx += adv;
  }

  // ---------- перенос длинных формул ----------
  static int _cmdKind(const char* nm) {                    // 2 = отношение, 1 = бинарная операция, 3 = пробел, 0 = обычное
    static const char* const RO_OPREL[] = {"approx","neq","ne","le","leq","ge","geq","equiv","to","rightarrow","Rightarrow","leftarrow",
      "Leftarrow","leftrightarrow","Leftrightarrow","longrightarrow","Longrightarrow","implies","iff","sim","simeq","cong","propto",
      "in","notin","subset","subseteq","supset","supseteq","ll","gg","mapsto"};
    static const char* const RO_OPBIN[] = {"pm","mp","cdot","times","div","cup","cap","ast","oplus","otimes","wedge","vee","setminus"};
    for (size_t k = 0; k < sizeof(RO_OPREL) / sizeof(RO_OPREL[0]); k++) if (!strcmp(nm, RO_OPREL[k])) return 2;
    for (size_t k = 0; k < sizeof(RO_OPBIN) / sizeof(RO_OPBIN[0]); k++) if (!strcmp(nm, RO_OPBIN[k])) return 1;
    if (!strcmp(nm, "quad") || !strcmp(nm, "qquad")) return 3;
    return 0;
  }
  static int _cpKind(uint16_t c) {
    switch (c) {
      case '=': case '<': case '>': case 0x2248: case 0x2260: case 0x2264: case 0x2265: case 0x2261: case 0x2192: case 0x21D2:
      case 0x21D4: case 0x2190: case 0x2208: case 0x2209: case 0x2282: case 0x2286: case 0x2283: case 0x2287: case 0x221D:
      case 0x226A: case 0x226B: case 0x223C: case 0x2243: case 0x2245: return 2;
      case '+': case '-': case 0xB1: case 0xD7: case 0xF7: case 0xB7: case 0x22C5: case 0x2212: case 0x2213: case 0x222A:
      case 0x2229: case 0x2217: return 1;
    }
    return 0;
  }
  // Ищет места переноса в [b,e): сразу после верхнеуровневой операции/отношения или пробела.
  // Не режет {...}, \left..\right, индексы/степени, \sqrt[n]. maxDepth — максимальная вложенность круглых скобок для переноса.
  int _mBreaks(const char* b, const char* e, const char** out, int maxN, int maxDepth) {
    int n = 0, depth = 0; bool prevOp = true; const char* i = b;
    while (i < e) {
      char c = *i;
      if (c == '{') { const char* m = _mMatch(i + 1); i = (m < e) ? m + 1 : e; prevOp = false; continue; }
      if (c == '\\') {
        const char* j = i + 1;
        if (_isCmd(j, "left")) {
          const char* k = j + 4;
          if (*k == '\\') { k++; if (*k) k++; } else if (*k) k++;
          const char* r = _mMatchRight(k);
          if (r >= e || !*r) { i = e; continue; }
          k = r + 6;
          if (*k == '\\') { k++; if (*k) k++; } else if (*k) k++;
          i = (k < e) ? k : e; prevOp = false; continue;
        }
        char nm[16]; uint8_t nn = 0; const char* k = j;
        if (isalpha((unsigned char)*k)) { while (isalpha((unsigned char)*k)) { if (nn < 15) nm[nn++] = *k; k++; } }
        else if (*k) nm[nn++] = *k++;
        nm[nn] = 0;
        i = (k < e) ? k : e;
        if (!strcmp(nm, "sqrt") && *i == '[') { const char* t = strchr(i, ']'); if (t && t < e) i = t + 1; }
        int kind = _cmdKind(nm);
        if (kind == 3) { if (i < e && depth <= maxDepth && n < maxN) out[n++] = i; continue; }
        if (kind == 0) { prevOp = false; continue; }
        bool brk = (kind == 2) || !prevOp;
        prevOp = true;
        if (brk && i < e && *i != '^' && *i != '_' && depth <= maxDepth && n < maxN) out[n++] = i;
        continue;
      }
      if (c == '^' || c == '_') {
        i++;
        if (i < e) {
          if (*i == '{') { const char* m = _mMatch(i + 1); i = (m < e) ? m + 1 : e; }
          else if (*i == '\\') { i++; if (isalpha((unsigned char)*i)) { while (i < e && isalpha((unsigned char)*i)) i++; } else if (i < e) i++; }
          else if (*i >= '0' && *i <= '9') { while (i < e && *i >= '0' && *i <= '9') i++; }
          else _u8next(i);
        }
        if (i > e) i = e;
        prevOp = false; continue;
      }
      uint16_t cp = _u8next(i);
      if (cp == ' ') { if (i < e && depth <= maxDepth && n < maxN) out[n++] = i; continue; }
      if (cp == '(' || cp == '[') { depth++; prevOp = true; continue; }
      if (cp == ')' || cp == ']') { if (depth > 0) depth--; prevOp = false; continue; }
      int kind = _cpKind(cp);
      if (kind == 0) { prevOp = false; continue; }
      bool brk = (kind == 2) || !prevOp;
      prevOp = true;
      if (brk && i < e && *i != '^' && *i != '_' && depth <= maxDepth && n < maxN) out[n++] = i;
    }
    return n;
  }
  // Делит формулу на куски (out[0..n], out[n]=e). Сначала пробует переносить только вне скобок, если не влезает — и внутри.
  int _mSplit(const char* b, const char* e, const char** out) {
    const char* br[24]; int n = 1;
    for (int pass = 0; pass < 2; pass++) {
      int nb = _mBreaks(b, e, br, 23, pass == 0 ? 0 : 99);
      n = 0; bool ok = true; const char* s = b;
      for (int k = 0; k <= nb; k++) {
        const char* en = k < nb ? br[k] : e;
        const char* t = s; ROBox bx = _mSeq(t, en, false, 0, 0, _sz, false);
        if (bx.w > _w - _rm) ok = false;
        out[n++] = s; s = en;
      }
      out[n] = e;
      if (ok) return n;
    }
    return n;
  }
  ROBox _printMathW(const char* f, bool center) {
    const char* ch[26]; int n = _mSplit(f, f + strlen(f), ch);
    int16_t cw[26], ca[26], cd[26];
    for (int k = 0; k < n; k++) { const char* t = ch[k]; ROBox bx = _mSeq(t, ch[k + 1], false, 0, 0, _sz, false); cw[k] = bx.w; ca[k] = bx.asc; cd[k] = bx.desc; }
    ROBox tot = _box(0, 0, 0); int i = 0; bool first = true; int16_t totH = 0, firstAsc = 0;
    while (i < n) {
      int st = i; int16_t w = 0, a = 0, d = 0;
      while (i < n && (i == st || w + cw[i] <= _w - _rm)) { w += cw[i]; a = _roMax(a, ca[i]); d = _roMax(d, cd[i]); i++; }
      int16_t x = center ? (_w - _rm - w) / 2 : (first ? _cx : 0);
      for (int k = st; k < i; k++) { const char* t = ch[k]; _mSeq(t, ch[k + 1], true, x, _cy + a, _sz, false); x += cw[k]; }
      if (first) firstAsc = a;
      first = false; tot.w = _roMax(tot.w, w); totH += a + d;
      _cx = 0; _cy += a + d + _ls; _checkOverflow();
    }
    tot.asc = firstAsc; tot.desc = totH - firstAsc;
    return tot;
  }

  // ---------- движок формул ----------
  static const char* _mMatch(const char* p) {            // p — сразу после '{', ищем парную '}'
    int d = 1;
    while (*p) {
      if (*p == '\\' && p[1]) { p += 2; continue; }
      if (*p == '{') d++; else if (*p == '}' && --d == 0) return p;
      p++;
    }
    return p;
  }
  static bool _isCmd(const char* p, const char* n) { size_t l = strlen(n); return !strncmp(p, n, l) && !isalpha((unsigned char)p[l]); }
  static const char* _mMatchRight(const char* p) {
    int d = 1;
    while (*p) {
      if (*p == '\\') {
        if (_isCmd(p + 1, "left")) d++;
        else if (_isCmd(p + 1, "right") && --d == 0) return p;
        p++; if (*p) p++;
        continue;
      }
      p++;
    }
    return p;
  }
  static char _dParse(const char*& p) {
    char d = *p; if (!d) return 0;
    if (d == '\\') { p++; d = *p; if (d) p++; return d; }
    p++; return d == '.' ? 0 : d;
  }
  void _dDraw(char d, int16_t x, int16_t top, int16_t bot) {   // растягиваемые скобки
    int16_t y1 = bot - 1, mid = (top + y1) / 2, h = bot - top;
    switch (d) {
      case '(': drawFastVLine(x + 2, top + 1, h - 2, _fg); drawPixel(x + 3, top, _fg); drawPixel(x + 3, y1, _fg); break;
      case ')': drawFastVLine(x + 1, top + 1, h - 2, _fg); drawPixel(x, top, _fg); drawPixel(x, y1, _fg); break;
      case '[': drawFastVLine(x + 1, top, h, _fg); drawFastHLine(x + 1, top, 3, _fg); drawFastHLine(x + 1, y1, 3, _fg); break;
      case ']': drawFastVLine(x + 2, top, h, _fg); drawFastHLine(x, top, 3, _fg); drawFastHLine(x, y1, 3, _fg); break;
      case '{': drawFastVLine(x + 2, top + 1, mid - top - 1, _fg); drawFastVLine(x + 2, mid + 1, y1 - mid - 1, _fg);
                drawPixel(x + 1, mid, _fg); drawPixel(x + 3, top, _fg); drawPixel(x + 3, y1, _fg); break;
      case '}': drawFastVLine(x + 1, top + 1, mid - top - 1, _fg); drawFastVLine(x + 1, mid + 1, y1 - mid - 1, _fg);
                drawPixel(x + 2, mid, _fg); drawPixel(x, top, _fg); drawPixel(x, y1, _fg); break;
      default:  drawFastVLine(x + 1, top, h, _fg); break;
    }
  }

  ROBox _mGlyph(uint16_t cp, bool draw, int16_t x, int16_t b, uint8_t s, bool sm) {
    if (sm) {
      uint16_t g = ro_mini(cp);
      if (g != 0xFFFF) { if (draw) _mini(g, x, b - 5 * s, s); return _box(4 * s, 5 * s, 0); }
    }
    uint8_t keep = _sz, bgk = _bg; _sz = s; _bg = TRANSPARENT;
    int16_t adv = _glyph(cp, x, b - 7 * s, draw);
    _sz = keep; _bg = bgk;
    return _box(adv, 7 * s, s);
  }
  ROBox _mWord(const char* w, bool draw, int16_t x, int16_t b, uint8_t s, bool sm) {
    ROBox r = _box(0, 0, 0);
    while (*w) { ROBox a = _mGlyph((uint8_t)*w++, draw, x + r.w, b, s, sm); r.w += a.w; r.asc = _roMax(r.asc, a.asc); r.desc = _roMax(r.desc, a.desc); }
    return r;
  }
  ROBox _mSeq(const char*& p, const char* end, bool draw, int16_t x, int16_t b, uint8_t s, bool sm) {
    ROBox r = _box(0, 0, 0);
    while (*p && (!end || p < end)) {
      ROBox a = _mTerm(p, draw, x + r.w, b, s, sm);
      r.w += a.w; r.asc = _roMax(r.asc, a.asc); r.desc = _roMax(r.desc, a.desc);
    }
    return r;
  }
  ROBox _mArg(const char*& p, bool draw, int16_t x, int16_t b, uint8_t s, bool sm) {
    if (*p == '{') { ++p; const char* e = _mMatch(p); ROBox r = _mSeq(p, e, draw, x, b, s, sm); p = *e ? e + 1 : e; return r; }
    if (*p >= '0' && *p <= '9') {
      ROBox r = _box(0, 0, 0);
      while (*p >= '0' && *p <= '9') { ROBox a = _mGlyph(*p++, draw, x + r.w, b, s, sm); r.w += a.w; r.asc = _roMax(r.asc, a.asc); r.desc = _roMax(r.desc, a.desc); }
      return r;
    }
    return _mAtom(p, draw, x, b, s, sm);
  }
  ROBox _mAtom(const char*& p, bool draw, int16_t x, int16_t b, uint8_t s, bool sm) {
    uint16_t c = _u8next(p); uint8_t vn, vd;
    if (c == '{') { const char* e = _mMatch(p); ROBox r = _mSeq(p, e, draw, x, b, s, sm); p = *e ? e + 1 : e; return r; }
    if (c == '\\') return _mCmd(p, draw, x, b, s, sm);
    if (c == ' ') return _box(3 * s, 0, 0);
    if (ro_vulgar(c, vn, vd)) { char t[16]; snprintf(t, sizeof t, "{%u}{%u}", vn, vd); const char* q = t; return _mFrac(q, draw, x, b, s, sm, false); }
    return _mGlyph(c, draw, x, b, s, sm);
  }
  // атом + индексы/степени
  ROBox _mTerm(const char*& p, bool draw, int16_t x, int16_t b, uint8_t s, bool sm) {
    const char* q = p; _mLim = false;
    ROBox base = _mAtom(q, false, 0, 0, s, sm);
    bool lim = _mLim && !sm;
    const char *sup = nullptr, *sub = nullptr, *e = q;
    while (*e == '^' || *e == '_') { char t = *e++; const char* st = e; _mArg(e, false, 0, 0, s, true); if (t == '^') sup = st; else sub = st; }
    if (!sup && !sub) { if (!draw) { p = q; return base; } return _mAtom(p, true, x, b, s, sm); }
    ROBox bu = _box(0, 0, 0), bs = _box(0, 0, 0);
    if (sup) { const char* t = sup; bu = _mArg(t, false, 0, 0, s, true); }
    if (sub) { const char* t = sub; bs = _mArg(t, false, 0, 0, s, true); }
    ROBox r;
    if (lim) {                                           // Σ, Π, lim: пределы сверху и снизу
      int16_t w = _roMax(base.w, _roMax(bu.w, bs.w));
      int16_t ub = b - base.asc - s - bu.desc, lb = b + base.desc + s + bs.asc;
      if (draw) {
        const char* t = p; _mAtom(t, true, x + (w - base.w) / 2, b, s, sm);
        if (sup) { const char* u = sup; _mArg(u, true, x + (w - bu.w) / 2, ub, s, true); }
        if (sub) { const char* u = sub; _mArg(u, true, x + (w - bs.w) / 2, lb, s, true); }
      }
      r = _box(w, base.asc + (sup ? s + bu.asc + bu.desc : 0), base.desc + (sub ? s + bs.asc + bs.desc : 0));
    } else {
      int16_t top = _roMax(base.asc, 7 * s);
      int16_t supB = b - top + bu.asc, subB = b + base.desc;
      if (sup && sub && supB + bu.desc > subB - bs.asc) supB = subB - bs.asc - bu.desc;
      if (draw) {
        const char* t = p; _mAtom(t, true, x, b, s, sm);
        if (sup) { const char* u = sup; _mArg(u, true, x + base.w, supB, s, true); }
        if (sub) { const char* u = sub; _mArg(u, true, x + base.w, subB, s, true); }
      }
      int16_t a = base.asc, d = base.desc;
      if (sup && b - (supB - bu.asc) > a) a = b - (supB - bu.asc);
      if (sub && subB + bs.desc - b > d) d = subB + bs.desc - b;
      r = _box(base.w + _roMax(bu.w, bs.w) + s, a, d);
    }
    p = e; return r;
  }
  // дробь: \frac — компактная (мини-шрифт), \dfrac — крупная
  ROBox _mFrac(const char*& p, bool draw, int16_t x, int16_t b, uint8_t s, bool sm, bool big) {
    bool fsm = big ? sm : true;
    const char* a = p; ROBox nn = _mArg(a, false, 0, 0, s, fsm);
    const char* c = a; ROBox dd = _mArg(c, false, 0, 0, s, fsm);
    int16_t w = _roMax(nn.w, dd.w) + 2 * s, yb = b - 4 * s;
    int16_t nb = yb - s - nn.desc, db = yb + 2 * s + dd.asc;
    if (draw) {
      fillRect(x, yb, w, s, _fg);
      const char* t = p; _mArg(t, true, x + (w - nn.w) / 2, nb, s, fsm);
      t = a; _mArg(t, true, x + (w - dd.w) / 2, db, s, fsm);
    }
    p = c;
    return _box(w, b - nb + nn.asc, db + dd.desc - b);
  }
  ROBox _mSqrt(const char*& p, bool draw, int16_t x, int16_t b, uint8_t s, bool sm) {
    const char *ip = nullptr, *ie = nullptr; ROBox ib = _box(0, 0, 0);
    if (*p == '[') { ie = strchr(p, ']'); if (ie) { ip = p + 1; const char* t = ip; ib = _mSeq(t, ie, false, 0, 0, s, true); p = ie + 1; } }
    const char* a = p; ROBox r = _mArg(a, false, 0, 0, s, sm);
    int16_t yTop = b - r.asc - 2 * s, yBot = b + r.desc - 1, H = yBot - yTop, rw = 5 + s;
    int16_t xr = x + (ib.w > 2 ? ib.w - 2 : 0), cx = xr + rw + 1;
    if (draw) {
      int16_t ty = yBot - (H / 3 > 2 ? H / 3 : 2);
      drawLine(xr, ty, xr + 2, yBot, _fg);
      drawLine(xr + 2, yBot, xr + rw - 1, yTop, _fg);
      fillRect(xr + rw - 1, yTop, (cx + r.w + 2) - (xr + rw - 1), s, _fg);
      if (ip) { const char* t = ip; _mSeq(t, ie, true, x, ty - 1, s, true); }
      const char* t = p; _mArg(t, true, cx, b, s, sm);
    }
    p = a;
    return _box(cx + r.w + 2 - x, r.asc + 2 * s, r.desc);
  }
  ROBox _mLine(const char*& p, bool draw, int16_t x, int16_t b, uint8_t s, bool sm, uint8_t kind) {  // 0 черта сверху, 1 снизу, 2 вектор
    const char* a = p; ROBox r = _mArg(a, false, 0, 0, s, sm);
    int16_t y0 = b - r.asc - 2 * s;
    if (draw) {
      const char* t = p; _mArg(t, true, x, b, s, sm);
      if (kind == 1) fillRect(x, b + r.desc, r.w, s, _fg);
      else {
        fillRect(x, y0, r.w, s, _fg);
        if (kind == 2) { _px(x + r.w - 2 * s, y0 - s, s); _px(x + r.w - 2 * s, y0 + s, s); }
      }
    }
    p = a;
    return _box(r.w, kind == 1 ? r.asc : r.asc + (kind == 2 ? 3 : 2) * s, kind == 1 ? r.desc + s : r.desc);
  }
  ROBox _mLeft(const char*& p, bool draw, int16_t x, int16_t b, uint8_t s, bool sm) {
    char d1 = _dParse(p);
    const char* e = _mMatchRight(p);
    const char* t = p; ROBox c = _mSeq(t, e, false, 0, 0, s, sm);
    const char* q = e; char d2 = 0;
    if (*q) { q += 6; d2 = _dParse(q); }
    bool tall = (c.asc + c.desc) > 8 * s;
    ROBox a1 = _box(0, 0, 0), a2 = a1;
    if (d1) a1 = tall ? _box(4, 0, 0) : _mGlyph(d1, false, 0, b, s, sm);
    if (d2) a2 = tall ? _box(4, 0, 0) : _mGlyph(d2, false, 0, b, s, sm);
    if (draw) {
      if (d1) { if (tall) _dDraw(d1, x, b - c.asc, b + c.desc); else _mGlyph(d1, true, x, b, s, sm); }
      const char* u = p; _mSeq(u, e, true, x + a1.w, b, s, sm);
      if (d2) { if (tall) _dDraw(d2, x + a1.w + c.w, b - c.asc, b + c.desc); else _mGlyph(d2, true, x + a1.w + c.w, b, s, sm); }
    }
    p = q;
    return _box(a1.w + c.w + a2.w, c.asc, c.desc);
  }
  ROBox _mCmd(const char*& p, bool draw, int16_t x, int16_t b, uint8_t s, bool sm) {
    char nm[16]; uint8_t n = 0;
    if (isalpha((unsigned char)*p)) { while (isalpha((unsigned char)*p)) { if (n < 15) nm[n++] = *p; p++; } }
    else if (*p) nm[n++] = *p++;
    nm[n] = 0;
    if (!strcmp(nm, ",")) return _box(2 * s, 0, 0);
    if (!strcmp(nm, ";")) return _box(4 * s, 0, 0);
    if (!strcmp(nm, " ")) return _box(3 * s, 0, 0);
    if (!strcmp(nm, "quad")) return _box(8 * s, 0, 0);
    if (!strcmp(nm, "frac") || !strcmp(nm, "tfrac")) return _mFrac(p, draw, x, b, s, sm, false);
    if (!strcmp(nm, "dfrac")) return _mFrac(p, draw, x, b, s, sm, true);
    if (!strcmp(nm, "sqrt")) return _mSqrt(p, draw, x, b, s, sm);
    if (!strcmp(nm, "overline") || !strcmp(nm, "bar")) return _mLine(p, draw, x, b, s, sm, 0);
    if (!strcmp(nm, "underline")) return _mLine(p, draw, x, b, s, sm, 1);
    if (!strcmp(nm, "vec")) return _mLine(p, draw, x, b, s, sm, 2);
    if (!strcmp(nm, "left")) return _mLeft(p, draw, x, b, s, sm);
    if (!strcmp(nm, "right")) { _dParse(p); return _box(0, 0, 0); }
    if (!strcmp(nm, "mathbb") || !strcmp(nm, "mathrm") || !strcmp(nm, "mathbf") || !strcmp(nm, "mathit") || !strcmp(nm, "operatorname"))
      return _mArg(p, draw, x, b, s, sm);
    if (!strcmp(nm, "text") && *p == '{') {
      const char* e = _mMatch(p + 1); const char* t = p + 1; ROBox r = _box(0, 0, 0);
      while (t < e) { ROBox a = _mGlyph(_u8next(t), draw, x + r.w, b, s, sm); r.w += a.w; r.asc = _roMax(r.asc, a.asc); r.desc = _roMax(r.desc, a.desc); }
      p = *e ? e + 1 : e; return r;
    }
    if (!strcmp(nm, "sum")) { _mLim = true; return _mGlyph(0x2211, draw, x, b, s, sm); }
    if (!strcmp(nm, "prod")) { _mLim = true; return _mGlyph(0x220F, draw, x, b, s, sm); }
    if (!strcmp(nm, "int") || !strcmp(nm, "oint")) return _mGlyph(0x222B, draw, x, b, s, sm);
    if (!strcmp(nm, "lim")) { ROBox r = _mWord("lim", draw, x, b, s, sm); _mLim = true; return r; }
    for (size_t k = 0; k < sizeof(RO_FN) / sizeof(RO_FN[0]); k++)
      if (!strcmp(nm, RO_FN[k])) return _mWord(nm, draw, x, b, s, sm);
    uint16_t cp = ro_sym(nm);
    if (cp) return _mGlyph(cp, draw, x, b, s, sm);
    if (n == 1) return _mGlyph((uint8_t)nm[0], draw, x, b, s, sm);   // \{ \} \$ \% \_ \^
    return _mWord(nm, draw, x, b, s, sm);
  }
};
