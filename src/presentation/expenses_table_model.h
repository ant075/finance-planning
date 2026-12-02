#pragma once

#include "../domain/amountconversionservice.h"
#include "../domain/expense.h"
#include <QAbstractTableModel>
#include <vector>

class ExpensesTableModel : public QAbstractTableModel
{
    Q_OBJECT
public:
    enum Column { ActiveColumn, NameColumn, AmountColumn, PeriodColumn, TagsColumn };

    explicit ExpensesTableModel(QObject *parent = nullptr);
    void setExpenses(std::vector<Expense> expenses, int targetPeriod);
    const Expense *expenseAt(int row) const;
    RationalMoney activeTotal() const;

signals:
    void activeChanged(std::int64_t id, bool active);

protected:
    int rowCount(const QModelIndex &parent = {}) const override;
    int columnCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    bool setData(const QModelIndex &index, const QVariant &value,
                 int role = Qt::EditRole) override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;

private:
    std::vector<Expense> expenses_;
    Period targetPeriod_ = Period::Month;
    bool asEntered_ = false;
    AmountConversionService converter_;
};
