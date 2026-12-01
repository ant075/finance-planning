#pragma once
#include "../infrastructure/databasemanager.h"
#include <QMainWindow>
class QTableWidget;
class QLabel;
class QComboBox;
class QLineEdit;
class QTableWidgetItem;
class MainWindow : public QMainWindow {
public:
  explicit MainWindow(QWidget *parent = nullptr);

private:
  void setupUi();
  void load();
  void addExpense();
  void editExpense();
  void removeExpense();
  void activeStateChanged(QTableWidgetItem *item);
  DatabaseManager db_;
  QTableWidget *table_{};
  QLabel *status_{};
  QLabel *total_{};
  QComboBox *period_{};
  QLineEdit *tagsFilter_{};
};
