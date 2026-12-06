# Сборка FlowerBox

Проект — C++17 + Qt 6, сборка через CMake. Требования — в [`srs/srs.md`](srs/srs.md).
Две программы: приложение **FlowerBox** (Android и ПК) и **FlowerBoxServer** — сервер магазина с панелью флориста (ПК).

## Структура

| Путь | Что внутри |
|------|------------|
| `src/core/` | Логика без интерфейса: упаковка, раскладка букета, каталог, расчёт корзины. Общая для приложения и сервера |
| `src/models/` | Модели для QML: цветы, конструктор, каталог, корзина, магазин (`Shop`) |
| `src/net/` | `ApiClient` — HTTP-клиент приложения, поиск сервера в сети по UDP |
| `src/server/` | Сервер: `HttpServer` (HTTP на QTcpServer), `TelegramBot` (коды входа), `ShopServer` (API и данные) |
| `qml/` | Интерфейс приложения: вкладки, экраны поверх вкладок (`pages/`), компоненты, `Theme`, `Nav`, `UserData` |
| `qml/server/` | Панель флориста |
| `resources/` | Логотип, иконки, картинки цветов, упаковок и букетов |
| `android/` | Манифест Android и иконка приложения |
| `tests/` | Qt Test: правила (`tst_packaging`, `tst_shop`) и сквозной тест приложение ↔ сервер (`tst_network`) |

## Сервер магазина

`Q:\build\FlowerBoxServer.exe` — окно с вкладками «Заказы», «Чаты», «Отзывы», «Каталог», «Сервер».
Сервер слушает порт 8080 и отвечает на поиск по сети (UDP 45454): телефон в той же Wi‑Fi сети находит его сам,
иначе адрес из вкладки «Сервер» вводится в приложении: Профиль → Сервер. При первом запуске Windows спросит
разрешение для сети — его нужно дать, иначе телефон не достучится. Данные лежат в `%APPDATA%\FlowerBox\FlowerBoxServer`.

Вход по коду через Telegram: создать бота у @BotFather (`/newbot`), вставить токен во вкладке «Сервер».
Без бота (или без доступа к Telegram) код входа показывается прямо в приложении.

| API | Что делает |
|-----|------------|
| `GET /api/ping`, `GET /api/catalog` | проверка связи, каталог и цены |
| `POST /api/auth/start`, `POST /api/auth/verify` | код входа (Telegram) и его проверка → токен |
| `POST /api/orders`, `GET /api/orders?client=` | заказ и статусы, которые ставит флорист |
| `GET/POST /api/chat` | переписка с флористом |
| `GET/POST /api/reviews` | общие отзывы |

Без сервера приложение работает автономно на встроенном каталоге.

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
Q:\build\tst_shop.exe
Q:\build\tst_network.exe
Q:\build\FlowerBoxServer.exe
Q:\build\FlowerBox.exe
```

`tst_network` поднимает свой сервер на порту 8080, поэтому перед ним окно FlowerBoxServer нужно закрыть.

В VS Code: откройте папку `Q:\`, выберите kit «GCC 13.1.0 x86_64-w64-mingw32» и `CMake: Build`.

## Ключи запуска

| Ключ | Действие |
|------|----------|
| `--tab N` | открыть вкладку N (0 — Главная … 4 — Профиль) |
| `--demo` | заполнить конструктор примером букета и открыть шаг упаковки |
| `--page имя` | открыть экран поверх вкладок: product, reviews, tracking, notifications, favorites, occasion, addresses, payments, settings, support, edit, server, intro, login |
| `--screenshot файл.png` | через 1,5 с сохранить снимок окна и закрыть приложение (данные — в отдельном чистом хранилище) |

У сервера есть `--tab N` (вкладка панели) и `--screenshot файл.png`.

## Сборка под Android

Нужны: компонент **Android** для Qt 6.11.2 (Qt Maintenance Tool), JDK 17 и Android SDK/NDK (Qt Creator → Настройки → SDKs → Android → Set Up SDK). Пути к JDK и SDK — без кириллицы и пробелов.

```
set JAVA_HOME=D:\Java\jdk-17
set PATH=D:\Java\jdk-17\bin;D:\qt\Tools\Ninja;D:\qt\Tools\CMake_64\bin;%PATH%
D:\qt\6.11.2\android_arm64_v8a\bin\qt-cmake.bat -S Q:/ -B Q:/build-apk -G Ninja -DCMAKE_BUILD_TYPE=Release -DQT_HOST_PATH=D:/qt/6.11.2/mingw_64 -DANDROID_SDK_ROOT=D:/Android/Sdk -DANDROID_NDK_ROOT=D:/Android/Sdk/ndk/27.2.12479018 -DQT_ANDROID_ABIS=arm64-v8a
cmake --build Q:/build-apk --target apk
```

Получится неподписанный `Q:/build-apk/android-build/build/outputs/apk/release/android-build-release-unsigned.apk`. Чтобы его можно было поставить на телефон, его выравнивают `zipalign` и подписывают `apksigner` из `D:\Android\Sdk\build-tools\36.0.0` (ключ создаётся `keytool -genkeypair`). Тесты под Android не собираются.
