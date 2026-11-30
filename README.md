# Планирование финансов

Приложение Qt5/QWidgets, C++17, PostgreSQL.

## Сборка приложения

```bash
mkdir -p build
cd build
qmake ../finance-planning.pro
make -j2
./finance-planning
```

Миграции находятся в `src/infrastructure/migrations/` и встраиваются в executable через `resources.qrc`.

## Настройка PostgreSQL

Скопируйте `.env.example` в `.env` рядом с собранным executable и укажите реквизиты базы данных:

```bash
cp .env.example build/.env
```

Приложение всегда ищет `.env` в каталоге самого executable, независимо от текущего рабочего каталога.

Приложение использует драйвер Qt `QPSQL`. Проверить его наличие можно через `QSqlDatabase::drivers()`; в списке должен быть `QPSQL`.

## Сборка тестов

```bash
mkdir -p build-tests
cd build-tests
qmake ../tests/tests.pro
make -j2
./finance-planning-tests
```

Для рациональной арифметики используется Boost.Multiprecision (`libboost-dev`).
