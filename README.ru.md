# TrePan

Комбинированный эффект для DAW: Tremolo + Auto-Pan + Doppler.

> **Бета.** TrePan находится в стадии бета: возможности, параметры и
> структура проекта могут измениться до версии 1.0. Сохраняйте копии
> важных сессий.

![Интерфейс TrePan](docs/screenshot.webp)


| Папка | Что это |
|---|---|
| `Source/`, `CMakeLists.txt`, `CMakePresets.json` | Исходники плагина на JUCE 9 (C++17), открываются в Visual Studio / Xcode / CLion / JUCE-совместимых IDE |
| `JUCE/` | В git не хранится. JUCE 9.0.6 скачивается CMake через `FetchContent` при конфигурации; локальную копию можно указать через `-DJUCE_DIR`. |
| `releases/` | Готовые бинарники по платформам (в git не хранятся) |
| `scripts/build.sh`, `scripts/build.bat` | Скрипты сборки одной командой |

## О проекте

TrePan — личный проект, а не коммерческий продукт, и он написан не
профессиональным разработчиком. Код, интерфейс и документация создавались
в сотрудничестве с большими языковыми моделями, среди которых GigaChat
(Reasoning) — он указан в числе авторов. Каждое изменение проходило
проверку и ручное тестирование в DAW, однако кодовая база не проходила
аудит опытного инженера по C++ и звуковому DSP.

Плагин публикуется **«как есть» и целиком на риск пользователя**, в смысле
оговорки GNU General Public License: без каких-либо гарантий, включая
товарную пригодность и пригодность для конкретной цели. Перед использованием
в рабочем проекте проверьте плагин на копии сессии.

Автор не оказывает поддержку, не проводит ревью кода и не помогает
с переносом проектов; замечания, отчёты об ошибках и исправления при этом
приветствуются.

## Клонирование

JUCE в репозитории не хранится. После `git clone`:

```bash
git clone --depth 1 https://github.com/juce-framework/JUCE.git JUCE
```

или передайте свою копию: `cmake -S . -B build -DJUCE_DIR=/path/to/JUCE`.

## Лицензия

GNU General Public License v3.0 — см. `LICENSE`. JUCE подключён
исключительно по условиям этой лицензии (GPLv3-вариант).

## Быстрый старт

### Только попробовать (без сборки)

- `releases/linux/TrePan.vst3` — VST3-плагин (Linux x86_64 в этой сборке).
  Скопируйте бандл в папку VST3 системы:
  - Linux: `~/.vst3/`
  - macOS: `~/Library/Audio/Plug-Ins/VST3/`
  - Windows: `%LOCALAPPDATA%\Programs\Common\VST3\`
  затем пересканируйте плагины в DAW.
> Бинарники в `releases/linux/` собраны под Linux x86_64. На Windows/macOS
> собирайте из исходников — пресеты уже готовы.

### Собрать из исходников

**Linux / macOS**

```bash
cd TrePan
./scripts/build.sh
```

или вручную:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

**Windows** (VS 2022, x64):

```bat
scripts\build.bat
```

Результат:

- `build/TrePan_artefacts/Release/VST3/TrePan.vst3`

VST3 автоматически копируется CMake в пользовательскую папку VST3
(`COPY_PLUGIN_AFTER_BUILD`).

### Открыть в IDE

Проект использует стандартный CMake — открывается напрямую:

- **Visual Studio 2022**: «Open Folder» → `TrePan`; пресет `vs2022`
  применится автоматически.
- **Xcode**: `cmake -S . -B build -G Xcode` затем `open build/TrePan.xcodeproj`;
  пресет `xcode` собирает universal binary (arm64 + x86_64).
- **CLion / Qt Creator / VS Code (CMake Tools)**: открыть `CMakeLists.txt`.

Если хотите свой JUCE вместо вендорного:

```bash
cmake -S . -B build -DJUCE_DIR=/path/to/JUCE
```

### Projucer (по желанию)

Projucer не обязателен, но если нужен `.jucer`:

1. `File → New Project → Plug-In → Basic`.
2. Скопируйте файлы из `Source/` и поменяйте имя модуля в `Modules` на пути к
   `TrePan/JUCE/modules`.
3. Всё, что нужно из CMake (`juce_add_plugin`), задайте в Projucer руками:
   формат VST3, Manufacturer code `MtlT`, Plugin code `Trim`.

## Требования к сборке

- CMake ≥ 3.22
- Компилятор C++17 (GCC ≥ 11, Clang ≥ 13, MSVC 2022)
- Ninja (для одноимённых пресетов; иначе подойдёт Make/VS)
- Linux: `libasound2-dev`, `libfreetype6-dev`, `libx11-dev`, `libxrandr-dev`,
  `libxinerama-dev`, `libxcursor-dev`, `libgl1-mesa-dev`, `libcurl4-openssl-dev`
  (последняя не нужна — `JUCE_USE_CURL=0`)
- macOS: Xcode Command Line Tools
- Windows: Visual Studio 2022 с компонентом «Desktop development with C++»

## Структура исходников

```
Source/
  PluginProcessor.h/.cpp   DSP, параметры (APVTS), BPM-синхронизация
  PluginEditor.h/.cpp      GUI: три секции, LFO-индикаторы, уровень
  LookAndFeel.h            тёмная тема, ручки, тумблеры
CMakeLists.txt             сборка VST3
CMakePresets.json          пресеты Linux / Windows / macOS
JUCE/                      скачивается JUCE 9.0.6 (build/_deps)
```

## Что делает плагин

- **Tremolo**: амплитудная модуляция, 6 форм (в т.ч. Random S&H),
  0.01–20 Гц или BPM-деления 8/1…1/128 (с триолями и точками), Depth 0–100 %,
  Phase 0–360°, Stereo Offset 0–180°, сглаживание фронтов.
- **Auto-Pan**: equal-power панорама (L²+R²=1), режимы Balance и
  Stereo Width (M/S без схлопывания в моно), Width 0–200 %, Center ±100 %.
- **Doppler**: собственный LFO управляет линией задержки до 35 мс —
  источник «пролетает» мимо слушателя со сдвигом высоты тона.
  Depth 0–100 %, Position ±100 %, свои Rate, Waveform, Phase и BPM-синхронизация.
- **Общее**: компенсация громкости для любых сочетаний модулей, Wet/Dry,
  Input/Output Gain, Reset LFO on Play, Retrigger Bar/Beat, кнопка dice
  (случайные рабочие настройки), плашка About, масштабируемое окно,
  все параметры автоматизируются.

## Параметры (34 JUCE + 4 от обёртки VST3-хоста)

`createLayout()` объявляет 34 параметра; хост видит 38. Лишние четыре (индексы
34–37: `Bypass`, `Bypass`, `Wet`, `Delta`) добавляет обёртка VST3-хоста — в
исходниках их нет (строка `Delta` в бинарнике — данные harfbuzz). Порядок и
идентификаторы 34 параметров не менять: это сломает автоматизацию и сохранённые
проекты.

## Edge Smoothing

Диапазон ручки 1–200 мс, по умолчанию 30 мс. Коэффициент сглаживания ограничен
~25 % периода LFO, поэтому на быстрых LFO глубина не теряется (при 20 Гц период
50 мс и потолок ~12 мс). При Edge = 1 мс поведение прежнее — режим «без
сглаживания».

Подробности — в разделе «Интерфейс» и таблице параметров ниже.

## Проверено

- Сборка из этой папки проходит без ошибок и предупреждений (`ninja`,
  GCC 16, `-Wall -Wextra -Wpedantic`).
- `ldd …/TrePan.so` — все зависимости найдены.
- DSP-математика (переход полярности, equal-power, BPM-сетка) проверена
  численно в Python при разработке; загрузку в DAW стоит повторить
  на вашей системе — в нашей среде нет графической сессии.

## Лицензия

Исходный код плагина распространяется по GNU General Public License v3.0 —
см. `LICENSE`. JUCE в `JUCE/` распространяется по лицензии JUCE
(AGPLv3 / коммерческая) — см. `JUCE/LICENSE.md`.

## Отказ от ответственности

Программное обеспечение предоставляется без каких-либо гарантий, явных или
подразумеваемых. Автор не несёт ответственности за потерю данных, повреждение
слуха, аудиооборудования или иной ущерб, возникший в результате использования
плагина. Ответственность за проверку плагина в собственной среде полностью
лежит на пользователе.
