# Сборка FlowerBox

Приложение — C++17 + Qt 6 (Qt Quick), сборка через CMake. Требования — в [`srs/srs.md`](srs/srs.md).

## Структура

| Путь | Что внутри |
|------|------------|
| `src/core/` | Логика без интерфейса (правила упаковки), её же проверяют тесты |
| `src/models/` | Модели для QML: список цветов, конструктор букета |
| `qml/` | Интерфейс: `Main.qml`, страницы вкладок, общие компоненты, `Theme.qml` со стилем |
| `resources/` | Логотип и иконки вкладок |
| `tests/` | Модульные тесты Qt Test |

## Сборка на ПК (Windows, MinGW)

Инструменты Qt не работают с кириллицей в пути, поэтому если репозиторий лежит в папке с русскими буквами, сначала подключите его как диск:

```
subst Q: "D:\УЧЕБА\ЖЦРПО\zhr\laba1zhr\SDLC"
```

Затем в cmd:

```
set PATH=D:\qt\Tools\mingw1310_64\bin;D:\qt\Tools\Ninja;D:\qt\Tools\CMake_64\bin;D:\qt\6.11.2\mingw_64\bin;%PATH%
cmake -S Q:/ -B Q:/build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_PREFIX_PATH=D:/qt/6.11.2/mingw_64
cmake --build Q:/build
Q:\build\tst_packaging.exe
Q:\build\FlowerBox.exe
```

В VS Code: откройте папку `Q:\`, выберите kit «GCC 13.1.0 x86_64-w64-mingw32» и `CMake: Build`.

## Ключи запуска

| Ключ | Действие |
|------|----------|
| `--tab N` | открыть вкладку N (0 — Главная … 4 — Профиль) |
| `--demo` | заполнить конструктор примером букета и открыть шаг упаковки |
| `--screenshot файл.png` | через 1,5 с сохранить снимок окна и закрыть приложение |

## Сборка под Android

Нужно доустановить: в Qt Maintenance Tool — компонент **Android** для Qt 6.11.2, JDK 17 и Android SDK/NDK (проще всего через Android Studio). После этого в CMake выбирается kit Android, и тот же проект собирается в APK.
