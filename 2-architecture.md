# Архитектура продукта «Планирование финансов»

## 1. Общая схема

Приложение строится по слоистой архитектуре:

```text
QWidgets UI
    ↓
Application / Use Cases
    ↓
Domain Model + Calculation Services
    ↓
Repositories
    ↓
PostgreSQL
```

Интерфейс не содержит SQL-запросов и формул пересчёта. Доступ к БД выполняется через репозитории, а бизнес-правила находятся в доменном и прикладном слоях.

## 2. Пользовательский интерфейс

Главное окно `MainWindow` содержит страницу статей расходов.

Страница должна включать:

- таблицу статей расходов;
- кнопки добавления, редактирования и удаления;
- выбор периода отображения: «как введено», день, неделя, месяц, два месяца, квартал, полугодие, год;
- фильтр по тегам с возможностью выбора нескольких тегов;
- общую сумму при выполнении условий, описанных ниже.

По умолчанию выбран период «месяц».

Для добавления и редактирования используется отдельный `ExpenseDialog` с полями:

- название;
- сумма;
- период;
- произвольное количество тегов, включая отсутствие тегов.

Таблица реализуется через `QTableView` и собственную модель `ExpensesTableModel`, унаследованную от `QAbstractTableModel`. Это позволит обновлять фильтрацию и пересчёт без ручного заполнения виджета.

Предлагаемая структура UI:

```text
MainWindow
 └── ExpensesPage
      ├── PeriodSelector
      ├── TagsFilter
      ├── ExpensesTableView
      ├── TotalAmountLabel
      └── ExpenseDialog
```

## 3. Доменная модель

Основные сущности:

```cpp
struct Expense
{
    std::int64_t id;
    std::string name;
    Money amount;
    Period period;
    bool isActive;
    std::vector<Tag> tags;
};
```

В доменной и прикладной логике используются стандартные типы C++17: `std::int64_t`, `std::string`, `std::vector` и `std::string_view`. Qt-типы используются на границах приложения: в QWidgets, Qt Model/View, signals/slots и `QSqlQuery`.

Это правило не запрещает стандартные типы в UI или Qt-типы внутри прикладного кода. Выбор определяется API: например, `QString` естественен для текста `QLineEdit`, а `std::vector` может использоваться для внутреннего хранения строк таблицы. Между слоями выполняется явное преобразование типов.

Период представляется перечислением:

```cpp
enum class Period
{
    Day,
    Week,
    Month,
    TwoMonths,
    Quarter,
    HalfYear,
    Year
};
```

Сумма не должна храниться в `double`. В PostgreSQL используется `NUMERIC(19, 2)`, а исходная сумма в приложении представляется классом `Money` на основе целого количества копеек (`std::int64_t`). Поскольку такой тип имеет конечный диапазон, база дополнительно ограничивает максимальную сумму значением `92233720368547758.07`.

Ограничения для суммы:

- нулевая сумма разрешена;
- отрицательная сумма запрещена;
- проверка выполняется в UI, прикладном слое и базе данных.

История изменений на текущем этапе не сохраняется.

## 4. Пересчёт сумм

Пересчёт выполняется отдельным сервисом:

```cpp
class AmountConversionService
{
public:
    RationalMoney convert(
        Money amount,
        Period source,
        Period target) const;
};
```

`RationalMoney` хранит сумму в копейках как точное рациональное число. `Money` получается только на границе отображения через `roundToMoney()`. Таким образом, и отдельные строки, и общая сумма до финального округления используют один контракт.

Формула:

```text
пересчитанная сумма = исходная сумма × коэффициент(source, target)
```

Используются только фиксированные коэффициенты из таблицы «Соотношения периодов расчёта». Даты и фактическая календарная длина месяцев не учитываются.

Таблица коэффициентов хранится в одном месте — в `PeriodConversionTable`. Все коэффициенты, включая целые значения (`30` как `30/1`), представляются точными рациональными числами:

```cpp
struct Rational
{
    boost::multiprecision::cpp_int numerator;
    boost::multiprecision::cpp_int denominator;
};
```

Арифметика пересчёта выполняется над рациональными значениями без промежуточного округления. Для числителя и знаменателя используется `boost::multiprecision::cpp_int`, чтобы исключить переполнение при сложении большого количества статей. Перед преобразованием в `Money` выполняется проверка попадания результата в диапазон `std::int64_t`; при выходе за диапазон операция завершается контролируемой ошибкой.

Если выбран режим «как введено», исходная сумма показывается без пересчёта.

## 5. Округление и общая сумма

Пересчитанная сумма каждой статьи для отображения округляется до копеек математическим округлением. При ровно половине копейки значение округляется от нуля. При этом общая сумма рассчитывается по неокруглённым рациональным пересчитанным значениям, после чего округляется до копеек только результат.

В общую сумму включаются только активные статьи. Неактивные статьи остаются в таблице, отображаются на светло-сером фоне и не добавляются к общей сумме.

Общая сумма отображается только при одновременном выполнении условий:

1. выбран хотя бы один тег для фильтрации;
2. выбран конкретный период отображения, а не режим «как введено».

Алгоритм:

```text
найти статьи, содержащие все выбранные теги
    ↓
пересчитать каждую сумму без промежуточного округления
    ↓
сложить неокруглённые суммы
    ↓
округлить итог до копеек
    ↓
показать общую сумму
```

Для строк таблицы применяется округление до копеек независимо от вычисления общей суммы.

## 6. Фильтрация по тегам

Фильтрация выполняется в PostgreSQL. Статья попадает в результат, только если содержит все выбранные теги.

Например, при выборе тегов `еда` и `дом` показываются только статьи, у которых одновременно есть оба тега.

Если теги не выбраны, фильтр не применяется. Однако общая сумма в этом случае не показывается, поскольку для неё требуется наличие выбранных тегов.

## 7. Прикладной слой

Основные сценарии:

- `CreateExpenseUseCase` — создание статьи;
- `UpdateExpenseUseCase` — изменение статьи и её тегов;
- `DeleteExpenseUseCase` — удаление статьи;
- `LoadExpensesUseCase` — загрузка статей;
- `FilterExpensesUseCase` — фильтрация по тегам;
- `CalculateDisplayedExpensesUseCase` — пересчёт сумм для выбранного периода.

Поток загрузки и отображения:

```text
пользователь изменяет период или теги
        ↓
ExpensesController
        ↓
ExpenseRepository загружает исходные статьи
        ↓
фильтрация по тегам
        ↓
AmountConversionService пересчитывает суммы
        ↓
расчёт общей суммы при выполнении условий
        ↓
ExpensesTableModel обновляет QTableView
```

В базе сохраняется только исходная статья. Пересчитанные суммы не сохраняются, поскольку зависят от выбранного пользователем периода просмотра.

## 8. Репозитории и PostgreSQL

Интерфейс репозитория:

```cpp
class IExpenseRepository
{
public:
    virtual std::vector<Expense> findAll() = 0;
    virtual std::vector<Expense> findByAllTags(
        const std::vector<std::int64_t>& tagIds) = 0;

    virtual std::int64_t create(const Expense& expense) = 0;
    virtual void update(const Expense& expense) = 0;
    virtual void remove(std::int64_t id) = 0;
};
```

Реализация — `PostgresExpenseRepository` на основе `QSqlDatabase` и `QSqlQuery` с параметризованными запросами. При пустом списке тегов прикладной слой вызывает `findAll()`. При непустом списке вызывается `findByAllTags()`; этот метод использует `GROUP BY` и `HAVING COUNT(DISTINCT ...)`, поэтому возвращает только статьи со всеми выбранными тегами. Фильтрация не дублируется в прикладном слое.

Изменение статьи и её тегов выполняется в одной транзакции:

```text
BEGIN
  изменить expenses
  удалить старые записи expense_tags
  добавить новые записи expense_tags
COMMIT
```

При ошибке выполняется `ROLLBACK`.

## 9. Схема базы данных

```sql
CREATE TABLE expenses (
    id          BIGSERIAL PRIMARY KEY,
    name        TEXT NOT NULL CHECK (btrim(name) <> ''),
    amount      NUMERIC(19, 2) NOT NULL
                CHECK (amount >= 0 AND amount <= 92233720368547758.07),
    period      SMALLINT NOT NULL CHECK (period IN (0, 1, 2, 3, 4, 5, 6)),
    is_active   BOOLEAN NOT NULL DEFAULT TRUE,
    created_at  TIMESTAMPTZ NOT NULL DEFAULT now(),
    updated_at  TIMESTAMPTZ NOT NULL DEFAULT now()
);

CREATE OR REPLACE FUNCTION set_updated_at()
RETURNS TRIGGER AS $$
BEGIN
    NEW.updated_at = now();
    RETURN NEW;
END;
$$ LANGUAGE plpgsql;

CREATE TRIGGER expenses_set_updated_at
BEFORE UPDATE ON expenses
FOR EACH ROW
EXECUTE FUNCTION set_updated_at();

CREATE TABLE tags (
    id    BIGSERIAL PRIMARY KEY,
    name  TEXT NOT NULL CHECK (btrim(name) <> '')
);

CREATE TABLE expense_tags (
    expense_id BIGINT NOT NULL REFERENCES expenses(id) ON DELETE CASCADE,
    tag_id     BIGINT NOT NULL REFERENCES tags(id) ON DELETE CASCADE,
    PRIMARY KEY (expense_id, tag_id)
);
```

Для выборки по тегам используется группировка с проверкой количества совпавших тегов:

```sql
SELECT e.id, e.name, e.amount, e.period
FROM expenses e
JOIN expense_tags et ON et.expense_id = e.id
JOIN tags t ON t.id = et.tag_id
WHERE t.id IN (...)
GROUP BY e.id
HAVING COUNT(DISTINCT t.id) = :selected_tag_count;
```

Рекомендуемые индексы:

```sql
CREATE INDEX idx_expense_tags_tag_id
    ON expense_tags(tag_id);

CREATE UNIQUE INDEX idx_tags_name_lower
    ON tags (lower(name));

CREATE INDEX idx_expenses_name
    ON expenses(name);
```

Тип `period` хранится как `SMALLINT`, соответствие значений enum задаётся приложением. Это проще расширять, чем PostgreSQL `ENUM`.

Значения `period` соответствуют `Period::Day = 0`, `Week = 1`, `Month = 2`, `TwoMonths = 3`, `Quarter = 4`, `HalfYear = 5`, `Year = 6`. Ограничение `CHECK` изменяется отдельной миграцией при добавлении нового периода.

Значение `NUMERIC` читается из PostgreSQL как десятичная строка (`QString`), а не как `double`, после чего преобразуется в стандартный строковый тип на границе инфраструктурного слоя. `Money::fromDecimalString(std::string_view)` проверяет максимум две цифры после десятичного разделителя, преобразует значение в копейки и проверяет диапазон `std::int64_t`.

При обновлении статьи поле `updated_at` меняется автоматически PostgreSQL-триггером. При создании статьи оно получает значение `now()`.

Теги нормализуются перед сохранением: удаляются пробелы в начале и конце, пустые имена запрещаются, сравнение и уникальность выполняются без учёта регистра. Существующий тег повторно используется по нормализованному имени. Неиспользуемые теги автоматически не удаляются.

## 10. Конфигурация подключения к БД

Реквизиты PostgreSQL приложение читает из файла `.env`.

Пример переменных:

```dotenv
DB_HOST=localhost
DB_PORT=5432
DB_NAME=finance_planning
DB_USER=finance_planning
DB_PASSWORD=change_me
```

За чтение и проверку конфигурации отвечает `DatabaseConfig` или `DatabaseManager`. В коде приложения и в репозитории реквизиты подключения не зашиваются.

Формат `.env`: UTF-8, одна переменная в строке в виде `KEY=VALUE`, допускаются пустые строки и комментарии, начинающиеся с `#`. Переменная `VALUE` не интерполируется. Для значений с пробелами поддерживаются одинарные или двойные кавычки.

Файл `.env` содержит секреты и не должен попадать в Git. В репозитории следует хранить только `.env.example` без настоящего пароля. При запуске приложение должно выдать понятное сообщение, если `.env` отсутствует или обязательная переменная не задана.

## 11. Управление соединением и миграции

`DatabaseManager` отвечает за:

- чтение `.env`;
- открытие и проверку подключения;
- создание соединения Qt SQL;
- транзакции;
- выполнение миграций;
- закрытие соединения.

Структуру БД следует создавать через последовательные миграции, а не через ручное изменение базы. Миграции хранятся в `src/infrastructure/migrations/` и запускаются при старте приложения.

Используется таблица:

```sql
CREATE TABLE schema_migrations (
    version     INTEGER PRIMARY KEY,
    applied_at  TIMESTAMPTZ NOT NULL DEFAULT now()
);
```

Каждая миграция имеет последовательный номер и выполняется в отдельной транзакции. После успешного выполнения её номер записывается в `schema_migrations`. При ошибке транзакция откатывается, номер не записывается, а запуск приложения завершается с ошибкой. Уже применённые миграции повторно не выполняются.

Исходные файлы миграций хранятся в `src/infrastructure/migrations/`. В проект добавляется Qt Resource Collection, например `resources.qrc`, который включает их в собранное приложение под путями `:/migrations/0001_init.sql`, `:/migrations/0002_...sql`. После сборки отдельный каталог `migrations/` рядом с executable не требуется: миграции читаются через `QResource`/`QFile` из ресурсов приложения. Каждая версия приложения содержит все миграции, необходимые для последовательного обновления базы.

## 12. Ошибки доменной арифметики

Доменная арифметика использует типизированные исключения:

```cpp
enum class ErrorCode
{
    DivisionByZero,
    Overflow,
    InvalidRational,
    InvalidMoney
};

class DomainError : public std::runtime_error
{
public:
    DomainError(ErrorCode code, const std::string& message);
    ErrorCode code() const noexcept;
};
```

Правила:

- знаменатель `Rational` не может быть равен нулю — `InvalidRational`;
- деление на рациональный ноль — `DivisionByZero`;
- знаменатель нормализуется к положительному значению, дробь сокращается;
- выход результата за диапазон `std::int64_t` при преобразовании в `Money` — `Overflow`;
- некорректное денежное значение или десятичная строка — `InvalidMoney`.

UI и прикладной слой перехватывают `DomainError`, показывают пользователю понятное сообщение и не сохраняют некорректные данные.

## 13. Структура проекта

```text
src/
├── main.cpp
├── app/
│   ├── application.cpp
│   └── application.h
├── domain/
│   ├── expense.h
│   ├── tag.h
│   ├── period.h
│   ├── money.h
│   ├── rational.h
│   ├── rationalmoney.h
│   ├── periodconversiontable.h
│   └── amountconversionservice.h
├── application/
│   ├── expenseusecases.h
│   └── expenseservice.cpp
├── infrastructure/
│   ├── databaseconfig.h
│   ├── databasemanager.h
│   ├── postgresexpenserepository.cpp
│   └── migrations/
├── presentation/
│   ├── mainwindow.ui
│   ├── expensespage.cpp
│   ├── expensedialog.cpp
│   ├── expensestablemodel.cpp
│   └── tagsfilterwidget.cpp
└── tests/
    ├── amountconversionservice_test.cpp
    ├── expensefilter_test.cpp
    └── totalamount_test.cpp
```

Файл `resources.qrc` располагается в корне проекта и включает SQL-файлы из `src/infrastructure/migrations/` в ресурсный раздел Qt.

## 14. Тестирование

Минимальный набор unit-тестов:

- пересчёт между всеми парами периодов;
- режим «как введено»;
- обработка нулевой суммы;
- запрет отрицательной суммы;
- фильтрация по всем выбранным тегам;
- отсутствие результата при нехватке хотя бы одного тега;
- округление строк до копеек;
- расчёт общей суммы по неокруглённым значениям;
- скрытие общей суммы без тегов и в режиме «как введено».
- проверка точности рациональных коэффициентов;
- интеграционные тесты PostgreSQL для миграций и репозиториев.

