#include "mainwindow.h"
#include "../domain/amountconversionservice.h"
#include "../infrastructure/databaseconfig.h"
#include "../infrastructure/expense_repository.h"
#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>
MainWindow::MainWindow(QWidget *p) : QMainWindow(p) {
  setupUi();
  try {
    auto c = DatabaseConfig::fromEnvFile(".env");
    QString e;
    if (!db_.open(c, &e) || !db_.migrate(&e)) {
      status_->setText("БД недоступна: " + e);
      return;
    }
    status_->setText("PostgreSQL подключён");
    load();
  } catch (const std::exception &e) {
    status_->setText(QString("Конфигурация БД: ") + e.what());
  }
}
void MainWindow::setupUi() {
  resize(900, 550);
  auto *w = new QWidget(this);
  auto *l = new QVBoxLayout(w);
  auto *controls = new QHBoxLayout;
  status_ = new QLabel("Подключение к БД...");
  period_ = new QComboBox;
  period_->addItem("Как введено", -1);
  for (auto p : allPeriods)
    period_->addItem(QString::fromUtf8(periodName(p).data()),
                     static_cast<int>(p));
  period_->setCurrentIndex(3);
  tagsFilter_ = new QLineEdit;
  tagsFilter_->setPlaceholderText("Теги через запятую");
  auto *add = new QPushButton("Добавить");
  auto *edit = new QPushButton("Изменить");
  auto *remove = new QPushButton("Удалить");
  controls->addWidget(new QLabel("Период:"));
  controls->addWidget(period_);
  controls->addWidget(new QLabel("Фильтр:"));
  controls->addWidget(tagsFilter_);
  controls->addWidget(add);
  controls->addWidget(edit);
  controls->addWidget(remove);
  l->addLayout(controls);
  l->addWidget(status_);
  table_ = new QTableWidget(0, 4);
  table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
  table_->setHorizontalHeaderLabels({"Название", "Сумма", "Период", "Теги"});
  table_->horizontalHeader()->setStretchLastSection(true);
  l->addWidget(table_);
  total_ = new QLabel;
  total_->setVisible(false);
  l->addWidget(total_);
  setCentralWidget(w);
  setWindowTitle("Планирование финансов");
  connect(add, &QPushButton::clicked, this, &MainWindow::addExpense);
  connect(edit, &QPushButton::clicked, this, &MainWindow::editExpense);
  connect(remove, &QPushButton::clicked, this, &MainWindow::removeExpense);
    connect(table_, &QTableWidget::cellDoubleClicked, this,
            [this](int, int) { editExpense(); });
  connect(period_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
          [this] { load(); });
  connect(tagsFilter_, &QLineEdit::textChanged, this, [this] { load(); });
}
void MainWindow::load() {
  if (!db_.database().isOpen())
    return;
  ExpenseRepository r(db_.database());
  std::vector<std::string> filterNames;
    for (const auto &part : tagsFilter_->text().split(',', Qt::SkipEmptyParts)) {
        const auto name = part.trimmed();
        bool duplicate = false;
        for (const auto &existing : filterNames)
            if (QString::fromStdString(existing).compare(name, Qt::CaseInsensitive) == 0)
                duplicate = true;
        if (!name.isEmpty() && !duplicate)
            filterNames.push_back(name.toStdString());
    }
  const auto ids = r.findTagIdsByNames(filterNames);
  auto rows = (filterNames.empty() || ids.size() != filterNames.size())
                  ? (filterNames.empty() ? r.findAll() : std::vector<Expense>{})
                  : r.findByAllTags(ids);
  const int targetValue = period_->currentData().toInt();
  AmountConversionService converter;
  RationalMoney total;
  const bool showTotal = !filterNames.empty() && targetValue >= 0;
  table_->setRowCount(static_cast<int>(rows.size()));
  for (int i = 0; i < table_->rowCount(); ++i) {
    const auto &e = rows[static_cast<size_t>(i)];
    QStringList tags;
    for (const auto &t : e.tags)
      tags << QString::fromStdString(t.name);
    const auto displayed =
        targetValue < 0 ? RationalMoney::fromMoney(e.amount)
                        : converter.convert(e.amount, e.period,
                                            static_cast<Period>(targetValue));
    if (showTotal)
      total = total + displayed;
    auto *nameItem = new QTableWidgetItem(QString::fromStdString(e.name));
    nameItem->setData(Qt::UserRole, QVariant::fromValue<qlonglong>(e.id));
    table_->setItem(i, 0, nameItem);
    table_->setItem(i, 1,
                    new QTableWidgetItem(QString::fromStdString(
                        displayed.roundToMoney().toDecimalString())));
    table_->setItem(
        i, 2,
        new QTableWidgetItem(QString::fromUtf8(periodName(e.period).data())));
    table_->setItem(i, 3, new QTableWidgetItem(tags.join(", ")));
  }
  total_->setVisible(showTotal);
  if (showTotal)
    total_->setText(
        "Общая сумма: " +
        QString::fromStdString(total.roundToMoney().toDecimalString()));
}
void MainWindow::removeExpense() {
  const int row = table_->currentRow();
  if (row < 0)
    return;
  auto result =
      QMessageBox::question(this, "Удаление", "Удалить выбранную статью?");
  if (result != QMessageBox::Yes)
    return;
  auto *item = table_->item(row, 0);
  if (!item)
    return;
  ExpenseRepository r(db_.database());
  r.remove(item->data(Qt::UserRole).toLongLong());
  load();
}
void MainWindow::addExpense() {
  QDialog dialog(this);
  dialog.setWindowTitle("Новая статья");
  QFormLayout form(&dialog);
  QLineEdit name, amount, tagInput;
  QComboBox period;
  for (auto p : allPeriods)
    period.addItem(QString::fromUtf8(periodName(p).data()),
                   static_cast<int>(p));
  form.addRow("Название", &name);
  form.addRow("Сумма", &amount);
  form.addRow("Период", &period);
  auto *tagsWidget = new QWidget(&dialog);
  auto *tagsLayout = new QVBoxLayout(tagsWidget);
  auto *tagControls = new QHBoxLayout;
  auto *addTag = new QPushButton("Добавить", tagsWidget);
  auto *removeTag = new QPushButton("Удалить", tagsWidget);
  auto *tagsList = new QListWidget(tagsWidget);
  tagInput.setPlaceholderText("Название тега");
  tagControls->addWidget(&tagInput);
  tagControls->addWidget(addTag);
  tagControls->addWidget(removeTag);
  tagsLayout->addLayout(tagControls);
  tagsLayout->addWidget(tagsList);
  tagsWidget->setMinimumHeight(110);
  form.addRow("Теги", tagsWidget);
  QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
  form.addRow(&buttons);
  connect(&buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
  connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
  auto addTagValue = [&]() {
    const auto value = tagInput.text().trimmed();
    if (value.isEmpty())
      return;
    for (int i = 0; i < tagsList->count(); ++i)
      if (tagsList->item(i)->text().compare(value, Qt::CaseInsensitive) == 0)
        return;
    tagsList->addItem(value);
    tagInput.clear();
    tagInput.setFocus();
  };
  connect(addTag, &QPushButton::clicked, addTagValue);
  connect(&tagInput, &QLineEdit::returnPressed, addTagValue);
  connect(removeTag, &QPushButton::clicked,
          [&]() { delete tagsList->takeItem(tagsList->currentRow()); });
  dialog.setTabOrder(&name, &amount);
  dialog.setTabOrder(&amount, &period);
  dialog.setTabOrder(&period, &tagInput);
  dialog.setTabOrder(&tagInput, addTag);
  dialog.setTabOrder(addTag, removeTag);
  dialog.setTabOrder(removeTag, tagsList);
  dialog.setTabOrder(tagsList, &buttons);
  name.setFocus();
  if (dialog.exec() != QDialog::Accepted)
    return;
  try {
    Expense e;
    e.name = name.text().trimmed().toStdString();
    e.amount =
        Money::fromDecimalString(amount.text().replace(',', '.').toStdString());
    e.period = static_cast<Period>(period.currentData().toInt());
    for (int i = 0; i < tagsList->count(); ++i) {
      Tag t;
      t.name = tagsList->item(i)->text().toStdString();
      e.tags.push_back(t);
    }
    ExpenseRepository r(db_.database());
    QString error;
    if (r.create(e, &error) == 0)
      QMessageBox::critical(this, "Ошибка сохранения",
                            error.isEmpty() ? "Не удалось сохранить статью"
                                            : error);
    else
      load();
  } catch (const std::exception &ex) {
    QMessageBox::warning(this, "Некорректные данные", ex.what());
  }
}

void MainWindow::editExpense() {
  const int row = table_->currentRow();
  if (row < 0)
    return;
  const auto id = table_->item(row, 0)->data(Qt::UserRole).toLongLong();
  ExpenseRepository repository(db_.database());
  Expense selected;
  bool found = false;
  for (const auto &item : repository.findAll())
    if (item.id == id) {
      selected = item;
      found = true;
      break;
    }
  if (!found)
    return;

  QDialog dialog(this);
  dialog.setWindowTitle("Изменить статью");
  QFormLayout form(&dialog);
  QLineEdit name(QString::fromStdString(selected.name)),
      amount(QString::fromStdString(selected.amount.toDecimalString())),
      tagInput;
  QComboBox period;
  for (auto p : allPeriods)
    period.addItem(QString::fromUtf8(periodName(p).data()),
                   static_cast<int>(p));
  period.setCurrentIndex(period.findData(static_cast<int>(selected.period)));
  auto *tagsWidget = new QWidget(&dialog);
  auto *tagsLayout = new QVBoxLayout(tagsWidget);
  auto *tagControls = new QHBoxLayout;
  auto *addTag = new QPushButton("Добавить", tagsWidget);
  auto *removeTag = new QPushButton("Удалить", tagsWidget);
  auto *tagsList = new QListWidget(tagsWidget);
  for (const auto &tag : selected.tags)
    tagsList->addItem(QString::fromStdString(tag.name));
  tagInput.setPlaceholderText("Название тега");
  tagControls->addWidget(&tagInput);
  tagControls->addWidget(addTag);
  tagControls->addWidget(removeTag);
  tagsLayout->addLayout(tagControls);
  tagsLayout->addWidget(tagsList);
  form.addRow("Название", &name);
  form.addRow("Сумма", &amount);
  form.addRow("Период", &period);
  form.addRow("Теги", tagsWidget);
  QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
  form.addRow(&buttons);
  auto addTagValue = [&]() {
    const auto value = tagInput.text().trimmed();
    if (value.isEmpty())
      return;
    for (int i = 0; i < tagsList->count(); ++i)
      if (tagsList->item(i)->text().compare(value, Qt::CaseInsensitive) == 0)
        return;
    tagsList->addItem(value);
    tagInput.clear();
  };
  connect(addTag, &QPushButton::clicked, addTagValue);
  connect(&tagInput, &QLineEdit::returnPressed, addTagValue);
  connect(removeTag, &QPushButton::clicked,
          [&]() { delete tagsList->takeItem(tagsList->currentRow()); });
  connect(&buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
  connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
  dialog.setTabOrder(&name, &amount);
  dialog.setTabOrder(&amount, &period);
  dialog.setTabOrder(&period, &tagInput);
  dialog.setTabOrder(&tagInput, addTag);
  dialog.setTabOrder(addTag, removeTag);
  dialog.setTabOrder(removeTag, tagsList);
  dialog.setTabOrder(tagsList, &buttons);
  name.setFocus();
  if (dialog.exec() != QDialog::Accepted)
    return;
  try {
    selected.name = name.text().trimmed().toStdString();
    selected.amount =
        Money::fromDecimalString(amount.text().replace(',', '.').toStdString());
    selected.period = static_cast<Period>(period.currentData().toInt());
    selected.tags.clear();
    for (int i = 0; i < tagsList->count(); ++i)
      selected.tags.push_back({0, tagsList->item(i)->text().toStdString()});
    QString error;
    if (!repository.update(selected, &error))
      QMessageBox::critical(this, "Ошибка сохранения", error);
    else
      load();
  } catch (const std::exception &ex) {
    QMessageBox::warning(this, "Некорректные данные", ex.what());
  }
}
