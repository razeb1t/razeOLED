# razeOLED  — [Русский](./README.md)

A powerful and versatile library for working with OLED displays based on **SSD1306** and **SH1106** controllers

The library inherits from the `Print` class (`oled.print()`, `oled.println()`, `oled.printf()`), supports UTF-8 with Cyrillic (including `Ё/ё`), Greek letters, currencies, arrows, and mathematical symbols, can render formulas in **mini-LaTeX** format with line wrapping, output paginated text for e-readers, draw primitives, and play animations/video from memory and the file system (`LittleFS` / `SPIFFS` / `SD`). An excellent tool for displaying mathematical, physical, and chemical formulas

---

## Table of Contents

1. [Installation](#installation)
2. [Quick Start](#quick-start)
3. [Initialization and Screen Control](#initialization-and-screen-control)
4. [Graphical Primitives](#graphical-primitives)
5. [Images and Video Playback](#images-and-video-playback)
6. [Text, Font, and Formatting](#text-font-and-formatting)
7. [Paginated Output and Reader Scrolling](#paginated-output-and-reader-scrolling)
8. [Formulas (mini-LaTeX) and `printRich`](#formulas-mini-latex-and-printrich)
9. [Supported Characters, Commands, and Functions](#supported-characters-commands-and-functions)

---

## Installation

### Via PlatformIO Registry
Add to `platformio.ini`:

```ini
lib_deps =
    https://github.com/razeb1t/razeOLED.git
```
### Quick Start:
```cpp
#include <Arduino.h>
#include <razeOLED.h>

razeOLED oled;

void setup() {
  Serial.begin(9600);

  // For SH1106 displays (often 1.3"), call BEFORE begin():
  // oled.setSH1106(true);
  // SSD1306 by default

  // begin(sda, scl, addr, width, height, freq)
  if (!oled.begin(21, 22, 0x3C, 128, 64, 400000)) {
    Serial.println("OLED not found on I2C");
    while (true) delay(100);
  }

  oled.clear();
  oled.setTextSize(1);
  oled.printRich("Hello, $ESP32$! $x = \\frac{-b \\pm \\sqrt{D}}{2a}$");
  oled.display();
}

void loop() {}
```
### Initialization and Screen Control
 * bool begin(int sda = -1, int scl = -1, uint8_t addr = 0x3C, uint8_t w = 128, uint8_t h = 64, uint32_t clk = 400000, TwoWire* wire = &Wire)
   Allocates the frame buffer (w * h) / 8 bytes, starts I2C (wire->begin(sda, scl) if sda >= 0 && scl >= 0, otherwise wire->begin()), sets the bus frequency clk, checks the device response at address addr, sends the controller initialization sequence, clears the buffer, and outputs an empty screen. Returns false if there was not enough memory for the buffer or the display did not respond on I2C.
 * void setSH1106(bool on)
   Switches the addressing mode for SH1106 (on = true, line-by-line writing with column 0x02) or SSD1306 (on = false, horizontal addressing 0x20 / 0x00). Must be called before begin().
 * void setClock(uint32_t hz)
   Changes the I2C bus frequency on the fly (e.g., 800000 or 1000000 for smoother video).
 * void display()
   Sends the contents of the internal frame buffer to the display. Until display() is called, changes are only drawn in RAM.
 * void clear()
   Fills the buffer with zeros (0x00) and resets the cursor to (0, 0).
 * void home()
   Resets the cursor to (0, 0) without clearing the buffer.
 * void setContrast(uint8_t v)
   Sets the contrast (0..255) via command 0x81.
 * void setBrightness(uint8_t v)
   Extended brightness adjustment (0..255): in addition to contrast 0x81, adjusts pre-charge (0xD9) and VCOMH level (0xDB), so the difference is noticeable even on modules that respond poorly to contrast alone.
 * void invert(bool on)
   Inverts the colors of the entire screen (true — 0xA7, false — 0xA6).
 * void flip(bool on)
   Rotates the image 180° (0xA0/0xA1 and 0xC0/0xC8).
 * void power(bool on)
   Turns the display on (0xAF) or off (0xAE) without losing the buffer in RAM.
 * uint8_t* buffer()
   Returns a direct pointer to the frame buffer (_w * _h / 8 bytes).
 * int16_t width() const and int16_t height() const
   Return the width and height of the screen in pixels.
### Drawing Colors
***Available values:***
 * BLACK (0) — turn off the pixel;
 * WHITE (1) — turn on the pixel;
 * INVERSE (2) — invert the current pixel (XOR);
 * TRANSPARENT (255) — transparent background (used for text background).
### Graphical Primitives
***All methods work with coordinates (x, y) and an optional color c = WHITE:***
 * void drawPixel(int16_t x, int16_t y, uint8_t c = WHITE) — draws a point with screen boundary checking.
 * void drawFastHLine(int16_t x, int16_t y, int16_t w, uint8_t c = WHITE) — horizontal line.
 * void drawFastVLine(int16_t x, int16_t y, int16_t h, uint8_t c = WHITE) — vertical line.
 * void drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t c = WHITE) — rectangle outline.
 * void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t c = WHITE) — filled rectangle.
 * void invertRect(int16_t x, int16_t y, int16_t w, int16_t h) — inverts the area w x h (INVERSE).
 * void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c = WHITE) — line segment using Bresenham's algorithm.
 * void drawCircle(int16_t cx, int16_t cy, int16_t r, uint8_t c = WHITE) — circle outline.
 * void fillCircle(int16_t cx, int16_t cy, int16_t r, uint8_t c = WHITE) — filled circle.
 * void drawTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint8_t c = WHITE) — triangle by three vertices.
 * void progressBar(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t percent) — progress bar frame and fill at 0..100%.
### Images and Video Playback
***The bitmap format follows the Adafruit GFX standard: row by row, most significant bit (0x80) — left pixel, row width (w + 7) / 8 bytes.***
 * void drawBitmap(int16_t x, int16_t y, const uint8_t* bmp, int16_t w, int16_t h, uint8_t color = WHITE, int16_t bg = -1)
   Draws a monochrome bitmap. If bg >= 0, zero bits are also filled with the bg color; if bg < 0, the background remains transparent.
 * void onAbort(ROAbortFn f)
   Registers a callback bool (*)(). If the function returns true, video playback (playFrames, playFlat, playFile) or the marquee will be interrupted.
 * void playFrames(const uint8_t* const* frames, uint16_t n, uint16_t fps = 15, bool loop = false)
   Plays an array of n pointers to full-screen frames at the specified fps with optional looping loop.
 * void playFlat(const uint8_t* data, uint16_t n, uint16_t fps = 15, bool loop = false)
   Plays n frames stored consecutively in a single flat array data (frame size ((w + 7) / 8) * h bytes).
 * bool playFile(fs::FS& fs, const char* path, uint16_t fps = 15, bool loop = false)
   Reads and plays a raw binary video stream from a file (LittleFS, SPIFFS, SD), where each frame occupies ((w + 7) / 8) * h bytes. Returns false if the file could not be opened or there was not enough memory for the frame buffer.
Example of playback from LittleFS:
```cpp
#include <LittleFS.h>
#include <razeOLED.h>

razeOLED oled;

bool stopRequested() {
  return digitalRead(0) == LOW; // abort by BOOT button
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
### Text, Font, and Formatting
***Position, Size, and Style***
 * void setCursor(int16_t x, int16_t y) / getCursorX() / getCursorY() — control the text cursor position.
 * void setTextSize(uint8_t s) — font scale (s = 0 is clamped to 1). Base character height — 8 * s pixels.
 * void setTextColor(uint8_t fg, uint8_t bg = TRANSPARENT) — character color and cell background color.
 * void setLineSpacing(uint8_t px) — additional line spacing in pixels (default 1). Final line height: lineHeight() = 8 * _sz + _ls.
 * void setWrap(bool on) — automatic wrapping when reaching the right edge during streaming output via Print (oled.print(...)).
 * void setMonospace(bool on) — false (default) enables proportional stepping by non-empty glyph columns (more text fits per line); true makes the step fixed.
 * void setBold(bool on) — thickens characters by s pixels horizontally.
 * void setUnderline(bool on) — underlines at the bottom of the line.
 * void setStrike(bool on) — strikethrough in the middle of the character.
 * void setOverflow(ROOverflow m, uint16_t pageDelayMs = 2000) — behavior when the cursor goes beyond the bottom edge of the screen during output via Print:
   * RO_CLIP — clip/go beyond the limits;
   * RO_SCROLL — automatically shift the buffer up (scrollUp);
   * RO_PAGE — on overflow, calls display(), waits pageDelayMs ms, clears the screen, and continues from (0, 0).
***Text Output and Measurement***
 * size_t write(uint8_t c) / print(...) / println(...) / printf(...) — standard output via Print with UTF-8 decoding. \t is output as 4 spaces.
 * int16_t drawText(int16_t x, int16_t y, const char* s) — draws a string without word wrapping (ignores \n) and returns its width in pixels.
 * int16_t textWidth(const char* s) — returns the width of the longest line in pixels (accounts for \n).
 * void printCentered(const char* s, int16_t y) — centers the string across the screen width at coordinate y.
 * void printRight(const char* s, int16_t y) — aligns the string to the right edge of the screen at coordinate y.
 * int16_t wrapText(const char* s, int16_t x0, int16_t y0, bool draw) — wraps text by words and by \n, splitting words longer than the screen by characters if necessary. If draw == false, only counts the number of lines. Updates _cx and _cy when draw == true.
 * void printWrapped(const char* s) — calls wrapText(s, _cx, _cy, true).
 * int16_t lineCount(const char* s) — returns the number of lines after wrapping.
 * void scrollUp(int16_t px) — shifts the frame buffer up by px pixels.
 * void marquee(int16_t y, const char* s, uint16_t ms = 15, uint8_t loops = 1) — blocking marquee from right to left.
### Paginated Output and Reader Scrolling
***For e-readers, menus, and long AI responses, tools for paginated calculation and scrolling are provided:***
 * void viewText(const char* s, int16_t topLine)
   Clears the buffer and renders text s with wrapping so that the line with index topLine starts at the top of the screen. Convenient for binding to "up/down" buttons or an encoder.
 * void setRightMargin(uint8_t px)
   Reserves px pixels on the right (e.g., for a scrollbar) for printRich(), printMath(), and printMathCentered().
 * void richBegin(int16_t bottom)
   Enables pagination control before calling printRich(s): sets the bottom boundary bottom (usually oled.height()). A line that does not fit entirely before bottom is not drawn (except when y <= 0, to avoid getting stuck on a too-tall line).
 * bool richStopped() const
   Returns true if printRich() stopped due to reaching the bottom page boundary.
 * int16_t richStopY() const
   Returns the y-coordinate of the top of the first line that did not fit on the page.
 * int16_t richEdgeTop() const and int16_t richEdgeH() const
   Return the top coordinate and full height of the line crossing the top edge (y <= 0) when scrolling with a negative y cursor.
 * void setDry(bool d)
   If d == true, printRich() performs geometry calculation without drawing to the buffer.
 * int16_t measureRich(const char* s)
   Calculates the total height of the printRich(s) block in pixels (accounting for the right margin and line spacing), preserving the current cursor state and page settings.
Example of vertical scrolling for long text with formulas:
```cpp
int16_t scrollY = 0;

void drawPage(const char* doc) {
  oled.clear();
  oled.setRightMargin(4);
  oled.setCursor(0, -scrollY);
  oled.richBegin(oled.height());
  oled.printRich(doc);

  // Simple scroll indicator on the right
  oled.drawFastVLine(oled.width() - 2, 0, oled.height(), WHITE);
  oled.display();
}
```
### Formulas (mini-LaTeX) and printRich
The library can parse mathematical expressions and output mixed text where formulas are enclosed in $ ... $ or even without them!.
***Methods for Formulas***
 * ROBox mathBox(const char* f)
   Calculates the metrics of formula block f: w (width), asc (height above the baseline), desc (depth below the baseline).
 * ROBox drawMath(int16_t x, int16_t y, const char* f)
   Draws formula f, where y is the top boundary of the formula block.
 * ROBox printMath(const char* f)
   Draws the formula from the current cursor position and automatically wraps long expressions to the next line (after relation signs =, ≈, ≠, ≤, ≥, →, ⇒, binary operations +, -, ±, ×, ÷, ·, ∪, ∩ and \quad / spaces, first at the top level of parentheses, and if necessary inside parentheses as well).
 * ROBox printMathCentered(const char* f)
   Same as above, but with each formula line centered horizontally.
 * void printRich(const char* s)
   Outputs a string with support for word wrapping, \n, long words, and embedded formulas in $...$. Automatically aligns elements of the same line to a common baseline, accounting for the height of fractions, roots, sums, and indices.
***Supported mini-LaTeX Constructs***
 * Fractions: \frac{a}{b} and \dfrac{a}{b} (or \tfrac{a}{b} — alias for a compact fraction), as well as ready-made Unicode fractions like ½, ⅓, ¼, ¾, ⅕, etc.
 * Roots: \sqrt{x} and roots of arbitrary degree \sqrt[3]{x}, \sqrt[n]{a+b}.
 * Superscripts and subscripts: x^2, x^{n+1}, a_i, a_{12}, as well as Unicode superscripts/subscripts (², ³, ₀, ₁, ₙ, ᵢ, etc.).
 * Operators with upper/lower limits: \sum_{i=1}^{n}, \prod_{k=1}^{m}, \lim_{x\to 0}, as well as \int and \oint.
 * Overlining, underlining, and vectors: \overline{AB} / \bar{x}, \underline{x}, \vec{a}.
 * Stretchable brackets: \left( ... \right), \left[ ... \right], \left\{ ... \right\} and vertical bars.
 * Formatting and text inside formulas: \text{words}, \mathrm{...}, \mathbf{...}, \mathit{...}, \mathbb{...}, \operatorname{...}.
 * Spacing in formulas: \, (narrow), \  (space), \; (medium), \quad (large).
### Supported Characters, Commands, and Functions
***Fonts and Tables (razeOLED_font.h)***
 * Main 5x7 font: ASCII 0x20..0x7E.
 * Extended table RO_EXT: full Cyrillic (Ё/ё, Б, Г, Д, Ж, З, И, Й, Л, П, У, Ф, Ц, Ч, Ш, Щ, Ъ, Ы, Ь, Э, Ю, Я and lowercase), Greek letters (Δ, Θ, Λ, Ψ, Ω, α, β, γ, δ, ε, θ, λ, μ, π, σ, ψ, ω), currencies and signs (₽, €, £, ¥, ¢, §, №, °, ±, ×, ÷, ·, ¬, «, », ¡, ¿), typography (—, ', ', ", ", „, •, …, ′, ″), arrows (←, ↑, →, ↓, ↔, ⇐, ⇒, ⇔) and mathematical symbols (∀, ∂, ∃, ∇, ∈, ∏, ∑, ∠, ∥, ∧, ∨, ∩, ∪, ∫, √, ∞, ∴, ∵, ≈, ≠, ≡, ≤, ≥, ⊂, ⊃, ⊆, ⊇, ⊥, ⌈, ⌉, ⌊, ⌋, ⟨, ⟩).
 * Aliases RO_ALIAS: Cyrillic characters that match Latin in appearance (А, В, Е, К, М, Н, О, Р, С, Т, Х, а, е, о, р, с, у, х, і), Greek letter variants, number sets (mathbb symbols C, N, Q, R, Z), hyphens/dashes, and various types of spaces.
 * Mini-font 3x5 (ro_mini): digits 0..9, Latin A..Z / a..z and basic signs (+, -, =, (, ), ., ,, /, *, :, ', <, >, °, %, !, ?, |, _) for superscripts, subscripts, and compact fractions.
Named commands (\...)
Commands of the form \alpha, \beta, \gamma, \delta, \epsilon, \varepsilon, \theta, \lambda, \mu, \nu, \pi, \rho, \sigma, \tau, \phi, \varphi, \chi, \psi, \omega, \Gamma, \Delta, \Theta, \Lambda, \Pi, \Sigma, \Phi, \Psi, \Omega, \infty, \pm, \times, \div, \cdot, \neq / \ne, \approx, \leq / \le, \geq / \ge, \equiv, \to / \rightarrow, \leftarrow, \leftrightarrow, \Rightarrow, \Leftarrow, \Leftrightarrow, \uparrow, \downarrow, \in, \notin, \cup, \cap, \subset, \supset, \subseteq, \supseteq, \forall, \exists, \nexists, \emptyset / \varnothing, \partial, \nabla, \angle, \perp, \parallel, \therefore, \because, \land / \wedge, \lor / \vee, \neg, \degree / \deg, \prime, \dots / \ldots / \cdots, \lfloor, \rfloor, \lceil, \rceil, \langle, \rangle, \ruble, \euro, \pounds are supported.
Functions printed as plain text (RO_FN)
log, ln, lg, sin, cos, tan, tg, ctg, cot, arcsin, arccos, arctan, arctg, sh, ch, th, exp, max, min, det, sup, inf, mod, gcd, lcm, dim, sgn, Re, Im.
