#pragma once

#include "../domain/expense.h"
#include <QDialog>

namespace Ui { class ExpenseDialog; }

class ExpenseDialog : public QDialog
{
public:
    explicit ExpenseDialog(QWidget *parent = nullptr);
    explicit ExpenseDialog(const Expense &expense, QWidget *parent = nullptr);
    ~ExpenseDialog() override;

    Expense expense() const;

private:
    void setup(const Expense *initial);

private slots:
    void addTag();

    Ui::ExpenseDialog *ui_{};
};
