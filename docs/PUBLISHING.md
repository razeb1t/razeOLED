# Как опубликовать razeOLED в реестре PlatformIO

После публикации библиотека доступна всем: её находят через поиск в PlatformIO (раздел Libraries в PlatformIO Home и команда `pio pkg search`),
а ставят строкой в `platformio.ini`. Публиковать можно бесплатно.

## 0. Что заменить перед публикацией

| Где | Что |
|-----|-----|
| `library.json`: `repository.url`, `homepage` | `YOUR_GITHUB` -> ваш ник на GitHub |
| `library.json`, `library.properties`, `LICENSE`: автор | `raze` -> ваше имя или ник |
| `README.md` | `YOUR_GITHUB` и `raze/razeOLED` (владелец пакета = ваше имя пользователя PlatformIO) |
| Имя пакета | `razeOLED` должно быть свободным: проверьте `pio pkg search razeOLED` |

Имя пакета (`name` в `library.json`) должно быть уникальным и не длиннее 50 символов. Ограничения по версиям: см. шаг 5.

## 1. Репозиторий на GitHub (рекомендуется)

Нужен публичный репозиторий, чтобы пользователи видели исходники, а PlatformIO брал из него автора и описание.

```bash
cd razeOLED
git init
git add .
git commit -m "razeOLED 1.0.0"
git branch -M main
git remote add origin https://github.com/ВАШ_НИК/razeOLED.git
git push -u origin main
git tag v1.0.0
git push origin v1.0.0
```

## 2. Установите PlatformIO Core и зарегистрируйтесь

Если у вас уже есть PlatformIO в VS Code, откройте его терминал: **PlatformIO -> Quick Access -> PlatformIO Core CLI**. Иначе:

```bash
pip install -U platformio
```

Создайте аккаунт (один раз):

```bash
pio account register
```

Введите имя пользователя, e-mail и пароль, затем подтвердите e-mail по письму. Можно зарегистрироваться и на сайте https://account.platformio.org.
Ваше имя пользователя станет **владельцем** пакета: библиотеку будут подключать как `ВАШ_НИК/razeOLED`.

Войдите в аккаунт:

```bash
pio account login
```

## 3. Проверьте пакет

В корне библиотеки (там, где `library.json`):

```bash
pio pkg pack
```

Команда проверяет `library.json` и собирает архив `razeOLED-1.0.0.tar.gz`. Посмотрите, что в него попало:

```bash
tar -tzf razeOLED-1.0.0.tar.gz
```

Должны быть `src/`, `examples/`, `tools/`, `docs/`, `README.md`, `LICENSE`, `library.json`. Если вышла ошибка, она подскажет, какое поле неверно.

## 4. Опубликуйте

```bash
pio pkg publish
```

Подтвердите публикацию. Когда пакет будет обработан, придёт письмо (отключить: `--no-notify`).

## 5. Важные правила

- Пара «имя + версия» занимается **навсегда**. Если вы опубликовали `1.0.0` и нашли ошибку, нельзя перезалить `1.0.0`: нужно поднять версию (`1.0.1`).
  Даже после `pio pkg unpublish` та же версия повторно недоступна.
- Версии по SemVer: `МАЖОР.МИНОР.ПАТЧ` (`1.0.0` -> `1.0.1` исправление, `1.1.0` новая возможность, `2.0.0` несовместимое изменение).
- Публикуйте только после того, как проверили, что примеры собираются.

## 6. Проверка после публикации

```bash
pio pkg search razeOLED
pio pkg show ВАШ_НИК/razeOLED
```

Страница в реестре: `https://registry.platformio.org/libraries/ВАШ_НИК/razeOLED`. Иногда поиску нужно несколько минут, чтобы увидеть новый пакет.

Проверьте установку в чистом проекте:

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
lib_deps = ВАШ_НИК/razeOLED@^1.0.0
```

```bash
pio run
```

## 7. Новая версия

1. Исправьте код.
2. Поднимите `version` в `library.json` **и** в `library.properties`, добавьте запись в `CHANGELOG.md` (и `RAZEOLED_VERSION` в `src/razeOLED.h`).
3. `git commit`, `git tag v1.0.1`, `git push --tags`.
4. `pio pkg pack` и `pio pkg publish`.

## 8. Автоматическая публикация через GitHub Actions (по желанию)

В репозитории уже лежат два сценария:

- `.github/workflows/ci.yml` - при каждом коммите собирает все примеры для `esp32dev`;
- `.github/workflows/publish.yml` - при создании релиза на GitHub публикует новую версию в реестр.

Чтобы публикация заработала:

1. Получите токен: `pio account token` (введите пароль, скопируйте токен).
2. На GitHub: репозиторий -> **Settings -> Secrets and variables -> Actions -> New repository secret**.
   Имя `PLATFORMIO_AUTH_TOKEN`, значение - токен.
3. Поднимите версию (шаг 7), затем **Releases -> Draft a new release**, тег `v1.0.1`, **Publish release**.

## 9. Arduino IDE (по желанию)

Файл `library.properties` уже есть, поэтому библиотеку можно ставить в Arduino IDE из ZIP.
Чтобы она появилась в встроенном менеджере библиотек Arduino, отдельно подайте заявку в репозиторий https://github.com/arduino/library-registry
(инструкция там же). К PlatformIO это не относится.

## Полезные команды

| Команда | Что делает |
|---------|-----------|
| `pio account show` | кто сейчас авторизован |
| `pio pkg pack` | проверка и сборка архива |
| `pio pkg publish` | публикация |
| `pio pkg unpublish ВАШ_НИК/razeOLED@1.0.0` | снять версию с публикации (версия остаётся занятой) |
| `pio access list` | список ваших пакетов |
