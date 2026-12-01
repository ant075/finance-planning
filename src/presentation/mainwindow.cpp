#include "mainwindow.h"
#include "../domain/amountconversionservice.h"
#include "../infrastructure/databaseconfig.h"
#include "../infrastructure/expense_repository.h"
#include "expense_dialog.h"
#include "ui_mainwindow.h"
#include "ui_expense_dialog.h"
#include <QCoreApplication>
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
#include <QSignalBlocker>
#include <QTableWidget>
#include <QVBoxLayout>
MainWindow::MainWindow(QWidget *p) : QMainWindow(p) {
  setupUi();
  try {
    const auto envPath = QCoreApplication::applicationDirPath().toStdString() + "/.env";
    auto c = DatabaseConfig::fromEnvFile(envPath);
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
  Ui::MainWindow ui;
  ui.setupUi(this);
  resize(900, 550);
  status_ = ui.statusLabel;
  table_ = ui.tableWidget;
  total_ = ui.totalLabel;
  period_ = ui.periodComboBox;
  tagsFilter_ = ui.tagsFilterLineEdit;
  auto *add = ui.addButton;
  auto *edit = ui.editButton;
  auto *remove = ui.removeButton;
  period_->addItem("Как введено", -1);
  for (auto p : allPeriods)
    period_->addItem(QString::fromUtf8(periodName(p).data()),
                     static_cast<int>(p));
  period_->setCurrentIndex(3);
  table_->setColumnCount(5);
  table_->setSelectionBehavior(QAbstractItemView::SelectRows);
  table_->horizontalHeader()->setStretchLastSection(true);
  connect(add, &QPushButton::clicked, this, &MainWindow::addExpense);
  connect(edit, &QPushButton::clicked, this, &MainWindow::editExpense);
  connect(remove, &QPushButton::clicked, this, &MainWindow::removeExpense);
  connect(table_, &QTableWidget::cellDoubleClicked, this,
          [this](int, int) { editExpense(); });
  connect(table_, &QTableWidget::itemChanged, this,
          [this](QTableWidgetItem *item) { activeStateChanged(item); });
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
  const QSignalBlocker blocker(table_);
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
    if (showTotal && e.isActive)
      total = total + displayed;
    auto *activeItem = new QTableWidgetItem;
    activeItem->setFlags(activeItem->flags() | Qt::ItemIsUserCheckable);
    activeItem->setCheckState(e.isActive ? Qt::Checked : Qt::Unchecked);
    activeItem->setData(Qt::UserRole, QVariant::fromValue<qlonglong>(e.id));
    auto *nameItem = new QTableWidgetItem(QString::fromStdString(e.name));
    nameItem->setData(Qt::UserRole, QVariant::fromValue<qlonglong>(e.id));
    table_->setItem(i, 0, activeItem);
    table_->setItem(i, 1, nameItem);
    table_->setItem(i, 2,
                    new QTableWidgetItem(QString::fromStdString(
                        displayed.roundToMoney().toDecimalString())));
    table_->setItem(
        i, 3,
        new QTableWidgetItem(QString::fromUtf8(periodName(e.period).data())));
    table_->setItem(i, 4, new QTableWidgetItem(tags.join(", ")));
    if (!e.isActive) {
      const QBrush inactiveBrush(QColor(235, 235, 235));
      for (int column = 0; column < table_->columnCount(); ++column)
        table_->item(i, column)->setBackground(inactiveBrush);
    }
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
  auto *item = table_->item(row, 1);
  if (!item)
    return;
  ExpenseRepository r(db_.database());
  r.remove(item->data(Qt::UserRole).toLongLong());
  load();
}
void MainWindow::activeStateChanged(QTableWidgetItem *item) {
  if (!item || item->column() != 0 || !db_.database().isOpen())
    return;
  QString error;
  const auto id = item->data(Qt::UserRole).toLongLong();
  if (!ExpenseRepository(db_.database()).setActive(id, item->checkState() == Qt::Checked, &error)) {
    QMessageBox::critical(this, "Ошибка сохранения", error);
    load();
    return;
  }
  load();
}
void MainWindow::addExpense() {
  ExpenseDialog dialog(this);
  if (dialog.exec() != QDialog::Accepted) return;
  try {
    QString error;
    if (ExpenseRepository(db_.database()).create(dialog.expense(), &error) == 0)
      QMessageBox::critical(this, "Ошибка сохранения", error);
    else load();
  } catch (const std::exception &ex) { QMessageBox::warning(this, "Некорректные данные", ex.what()); }
}

void MainWindow::editExpense() {
  const int row = table_->currentRow();
  if (row < 0) return;
  const auto id = table_->item(row, 1)->data(Qt::UserRole).toLongLong();
  ExpenseRepository repository(db_.database());
  Expense selected;
  bool found = false;
  for (const auto &item : repository.findAll()) if (item.id == id) { selected = item; found = true; break; }
  if (!found) return;
  ExpenseDialog dialog(selected, this);
  if (dialog.exec() != QDialog::Accepted) return;
  try {
    Expense changed = dialog.expense(); changed.id = selected.id;
    QString error;
    if (!repository.update(changed, &error)) QMessageBox::critical(this, "Ошибка сохранения", error);
    else load();
  } catch (const std::exception &ex) { QMessageBox::warning(this, "Некорректные данные", ex.what()); }
}
