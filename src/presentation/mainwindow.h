#pragma once
#include "../infrastructure/databasemanager.h"
#include <QMainWindow>
#include "expenses_table_model.h"
#include "expenses_sort_filter_proxy_model.h"
class QTableView;
class QLabel;
class QComboBox;
class QLineEdit;
class MainWindow : public QMainWindow {
public:
  explicit MainWindow(QWidget *parent = nullptr);

private:
  void setupUi();
  void load();
  void updateTotal();
  void addExpense();
  void editExpense();
  void removeExpense();
  void activeStateChanged(std::int64_t id, bool active);
  DatabaseManager db_;
  QTableView *table_{};
  ExpensesTableModel *model_{};
  ExpensesSortFilterProxyModel *proxy_{};
  QLabel *status_{};
  QLabel *total_{};
  QComboBox *period_{};
  QLineEdit *tagsFilter_{};
};
