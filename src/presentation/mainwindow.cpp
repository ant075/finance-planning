#include "mainwindow.h"
#include "../domain/amountconversionservice.h"
#include "../infrastructure/databaseconfig.h"
#include "../infrastructure/expense_repository.h"
#include "ui_mainwindow.h"
#include "ui_expense_dialog.h"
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
  table_->setColumnCount(4);
  table_->setSelectionBehavior(QAbstractItemView::SelectRows);
  table_->horizontalHeader()->setStretchLastSection(true);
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
  QDialog dialog(this); Ui::ExpenseDialog ui; ui.setupUi(&dialog);
  for (auto p : allPeriods) ui.periodComboBox->addItem(QString::fromUtf8(periodName(p).data()), static_cast<int>(p));
  auto addTagValue = [&]() { const auto value=ui.tagInput->text().trimmed(); if(value.isEmpty())return; for(int i=0;i<ui.tagsList->count();++i) if(ui.tagsList->item(i)->text().compare(value,Qt::CaseInsensitive)==0)return; ui.tagsList->addItem(value); ui.tagInput->clear(); ui.tagInput->setFocus(); };
  connect(ui.addTagButton,&QPushButton::clicked,addTagValue); connect(ui.tagInput,&QLineEdit::returnPressed,addTagValue); connect(ui.removeTagButton,&QPushButton::clicked,[&](){delete ui.tagsList->takeItem(ui.tagsList->currentRow());}); connect(ui.buttonBox,&QDialogButtonBox::accepted,&dialog,&QDialog::accept); connect(ui.buttonBox,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
  dialog.setTabOrder(ui.nameEdit,ui.amountEdit); dialog.setTabOrder(ui.amountEdit,ui.periodComboBox); dialog.setTabOrder(ui.periodComboBox,ui.tagInput); dialog.setTabOrder(ui.tagInput,ui.addTagButton); dialog.setTabOrder(ui.addTagButton,ui.removeTagButton); dialog.setTabOrder(ui.removeTagButton,ui.tagsList); dialog.setTabOrder(ui.tagsList,ui.buttonBox); ui.nameEdit->setFocus();
  if (dialog.exec() != QDialog::Accepted) return;
  try {
    Expense e;
    e.name = ui.nameEdit->text().trimmed().toStdString(); e.amount = Money::fromDecimalString(ui.amountEdit->text().replace(',', '.').toStdString()); e.period = static_cast<Period>(ui.periodComboBox->currentData().toInt());
    for(int i=0;i<ui.tagsList->count();++i) e.tags.push_back({0,ui.tagsList->item(i)->text().toStdString()});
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

  QDialog dialog(this); Ui::ExpenseDialog ui; ui.setupUi(&dialog);
  ui.nameEdit->setText(QString::fromStdString(selected.name)); ui.amountEdit->setText(QString::fromStdString(selected.amount.toDecimalString()));
  for (auto p : allPeriods)
    ui.periodComboBox->addItem(QString::fromUtf8(periodName(p).data()), static_cast<int>(p));
  ui.periodComboBox->setCurrentIndex(ui.periodComboBox->findData(static_cast<int>(selected.period)));
  for(const auto& tag:selected.tags) ui.tagsList->addItem(QString::fromStdString(tag.name));
  auto addTagValue=[&](){const auto value=ui.tagInput->text().trimmed();if(value.isEmpty())return;for(int i=0;i<ui.tagsList->count();++i)if(ui.tagsList->item(i)->text().compare(value,Qt::CaseInsensitive)==0)return;ui.tagsList->addItem(value);ui.tagInput->clear();};
  connect(ui.addTagButton,&QPushButton::clicked,addTagValue);connect(ui.tagInput,&QLineEdit::returnPressed,addTagValue);connect(ui.removeTagButton,&QPushButton::clicked,[&](){delete ui.tagsList->takeItem(ui.tagsList->currentRow());});connect(ui.buttonBox,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);connect(ui.buttonBox,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
  dialog.setTabOrder(ui.nameEdit,ui.amountEdit);dialog.setTabOrder(ui.amountEdit,ui.periodComboBox);dialog.setTabOrder(ui.periodComboBox,ui.tagInput);dialog.setTabOrder(ui.tagInput,ui.addTagButton);dialog.setTabOrder(ui.addTagButton,ui.removeTagButton);dialog.setTabOrder(ui.removeTagButton,ui.tagsList);dialog.setTabOrder(ui.tagsList,ui.buttonBox);ui.nameEdit->setFocus();
  if (dialog.exec() != QDialog::Accepted)
    return;
  try {
    selected.name = ui.nameEdit->text().trimmed().toStdString();
    selected.amount = Money::fromDecimalString(ui.amountEdit->text().replace(',', '.').toStdString());
    selected.period = static_cast<Period>(ui.periodComboBox->currentData().toInt());
    selected.tags.clear();
    for (int i = 0; i < ui.tagsList->count(); ++i)
      selected.tags.push_back({0, ui.tagsList->item(i)->text().toStdString()});
    QString error;
    if (!repository.update(selected, &error))
      QMessageBox::critical(this, "Ошибка сохранения", error);
    else
      load();
  } catch (const std::exception &ex) {
    QMessageBox::warning(this, "Некорректные данные", ex.what());
  }
}
