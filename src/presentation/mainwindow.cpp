#include "mainwindow.h"
#include "../domain/amountconversionservice.h"
#include "../infrastructure/databaseconfig.h"
#include "../infrastructure/expense_repository.h"
#include "expense_dialog.h"
#include "active_checkbox_delegate.h"
#include "ui_mainwindow.h"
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
#include <QTableView>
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
  model_ = new ExpensesTableModel(this);
  proxy_ = new ExpensesSortFilterProxyModel(this);
  proxy_->setSourceModel(model_);
  proxy_->setDynamicSortFilter(false);
  table_->setModel(proxy_);
  table_->setItemDelegateForColumn(ExpensesTableModel::ActiveColumn,
                                   new ActiveCheckBoxDelegate(table_));
  table_->setSelectionBehavior(QAbstractItemView::SelectRows);
  table_->setSelectionMode(QAbstractItemView::SingleSelection);
  table_->setSortingEnabled(true);
  table_->horizontalHeader()->setStretchLastSection(true);
  connect(add, &QPushButton::clicked, this, &MainWindow::addExpense);
  connect(edit, &QPushButton::clicked, this, &MainWindow::editExpense);
  connect(remove, &QPushButton::clicked, this, &MainWindow::removeExpense);
  connect(table_, &QTableView::doubleClicked, this,
          [this](const QModelIndex &) { editExpense(); });
  connect(model_, &ExpensesTableModel::activeChanged, this,
          [this](std::int64_t id, bool active) { activeStateChanged(id, active); });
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
  model_->setExpenses(std::move(rows), targetValue);
  updateTotal();
}
void MainWindow::updateTotal() {
  if (!model_ || !total_ || !period_ || !tagsFilter_)
    return;
  const bool hasTags = !tagsFilter_->text().trimmed().isEmpty();
  const bool showTotal = hasTags && period_->currentData().toInt() >= 0;
  total_->setVisible(showTotal);
  if (showTotal)
    total_->setText("Общая сумма: " + QString::fromStdString(model_->activeTotal().roundToMoney().toDecimalString()));
}
void MainWindow::removeExpense() {
  const QModelIndex proxyIndex = table_->currentIndex();
  if (!proxyIndex.isValid())
    return;
  auto result =
      QMessageBox::question(this, "Удаление", "Удалить выбранную статью?");
  if (result != QMessageBox::Yes)
    return;
  const QModelIndex sourceIndex = proxy_->mapToSource(proxyIndex.sibling(proxyIndex.row(), 1));
  const auto *expense = model_->expenseAt(sourceIndex.row());
  if (!expense) return;
  ExpenseRepository r(db_.database());
  r.remove(expense->id);
  load();
}
void MainWindow::activeStateChanged(std::int64_t id, bool active) {
  if (!db_.database().isOpen())
    return;
  QString error;
  if (!ExpenseRepository(db_.database()).setActive(id, active, &error)) {
    QMessageBox::critical(this, "Ошибка сохранения", error);
    load();
    return;
  }
  updateTotal();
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
  const QModelIndex proxyIndex = table_->currentIndex();
  if (!proxyIndex.isValid()) return;
  const QModelIndex sourceIndex = proxy_->mapToSource(proxyIndex.sibling(proxyIndex.row(), 1));
  const auto *current = model_->expenseAt(sourceIndex.row());
  if (!current) return;
  const auto id = current->id;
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
